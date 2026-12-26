#!/usr/bin/env bash
# Server protection checks. Add future protections as separate check_* functions.
# Usage: sudo bash server-protect.sh [--check]
# --check reports only; default applies applicable mitigations and verifies them.
set -Eeuo pipefail

MODE=apply
case "${1:-}" in
    "") ;;
    --check) MODE=check ;;
    -h|--help)
        printf 'Usage: %s [--check]\n  --check  Audit only; do not modify the host.\n' "$0"
        exit 0 ;;
    *) printf 'Unknown option: %s\n' "$1" >&2; exit 2 ;;
esac
if (( $# > 1 )); then echo 'Too many arguments.' >&2; exit 2; fi

if [[ $MODE == apply && $EUID -ne 0 ]]; then
    echo 'Apply mode requires root. Use sudo or --check.' >&2
    exit 1
fi
if [[ $(uname -s) != Linux ]]; then
    echo 'This script currently supports Linux only.' >&2
    exit 1
fi

PASS=0
CHANGED=0
WARN=0
FAIL=0
report() {
    local state=$1 check=$2 message=$3
    printf '[%-7s] %-28s %s\n' "$state" "$check" "$message"
    case $state in
        OK|SKIP) PASS=$((PASS + 1)) ;;
        FIXED) CHANGED=$((CHANGED + 1)) ;;
        WARN) WARN=$((WARN + 1)) ;;
        FAIL) FAIL=$((FAIL + 1)) ;;
    esac
}

# This is a conservative version assessment for Ubuntu's stock 4.15 generic
# Bionic kernel only. Other kernel flavors/distributions require manual review.
kernel_patched_dirty_frag() {
    local release=$1
    if [[ $release =~ ^4\.15\.0-([0-9]+)-generic$ ]] && [[ ${BASH_REMATCH[1]} -ge 251 ]]; then
        return 0
    fi
    return 1
}

module_config() {
    # Print m, y, or n. Missing config is UNKNOWN, not proof of absence.
    local option=$1 config=$2 value
    [[ -r $config ]] || { printf '?'; return; }
    value=$(grep -E "^CONFIG_${option}=[my]$" "$config" || true)
    case $value in
        *=m) printf m ;;
        *=y) printf y ;;
        *) if grep -Fqx "# CONFIG_${option} is not set" "$config"; then
               printf n
           else
               printf '?'
           fi ;;
    esac
}

module_loaded() {
    local name=$1
    [[ -r /proc/modules ]] && grep -qE "^${name}[[:space:]]" /proc/modules
}

module_blocked() {
    local name=$1 output
    output=$(modprobe -n -v "$name" 2>&1) || return 1
    grep -Eq '^install[[:space:]]+(/bin/false|/usr/bin/false)([[:space:]]|$)' <<< "$output"
}

check_dirty_frag() {
    local id='Dirty Frag (CVE-2026-43284, CVE-2026-43500)'
    local release config esp4 esp6 rxrpc module
    local conf=/etc/modprobe.d/dirty-frag.conf
    local required=$'install esp4 /bin/false\ninstall esp6 /bin/false\ninstall rxrpc /bin/false'
    local -a missing=() loaded=()
    printf '\nChecking: %s\n' "$id"
    release=$(uname -r)
    printf 'Kernel: %s\n' "$release"

    if [[ -r /etc/os-release ]]; then
        # os-release is maintained by the operating system.
        . /etc/os-release
    fi
    if [[ ${ID:-} == ubuntu && ${VERSION_ID:-} == 18.04 ]] && kernel_patched_dirty_frag "$release"; then
        report OK "$id" 'Running stock Ubuntu 18.04 generic kernel is at or above the known fixed 4.15.0-251 build; no workaround needed.'
        return
    fi

    if ! command -v modprobe >/dev/null 2>&1; then
        report WARN "$id" 'modprobe unavailable; cannot inspect or enforce module restrictions.'
        return
    fi
    config="/boot/config-$release"
    esp4=$(module_config INET_ESP "$config")
    esp6=$(module_config INET6_ESP "$config")
    rxrpc=$(module_config AF_RXRPC "$config")
    printf 'Kernel options: INET_ESP=%s INET6_ESP=%s AF_RXRPC=%s\n' "$esp4" "$esp6" "$rxrpc"

    if [[ $esp4 == y || $esp6 == y || $rxrpc == y ]]; then
        report WARN "$id" 'An affected subsystem is built into the kernel; module blocking alone cannot protect it. Update kernel.'
        return
    fi
    if [[ $esp4 == '?' || $esp6 == '?' || $rxrpc == '?' ]]; then
        report WARN "$id" 'Kernel configuration is unavailable or incomplete; cannot safely assess exposure.'
        return
    fi
    if [[ $esp4 == n && $esp6 == n && $rxrpc == n ]]; then
        report SKIP "$id" 'All three affected subsystems are disabled in this kernel.'
        return
    fi

    for module in esp4 esp6 rxrpc; do
        if module_loaded "$module"; then loaded+=("$module"); fi
        if ! module_blocked "$module"; then missing+=("$module"); fi
    done

    if (( ${#loaded[@]} == 0 && ${#missing[@]} == 0 )); then
        report OK "$id" 'All affected modules unloaded and normal modprobe loads blocked; no action needed.'
        return
    fi

    if [[ $MODE == check ]]; then
        report WARN "$id" "Action needed: loaded [${loaded[*]:-none}], not blocked [${missing[*]:-none}]."
        return
    fi

    if (( ${#missing[@]} > 0 )); then
        printf 'Action: write %s (module-load restrictions)\n' "$conf"
        # Preserve unrelated administrators' rules in a file if it already exists,
        # but avoid overwriting unknown custom configuration.
        if [[ -e $conf ]] && [[ $(cat "$conf") != "$required" ]]; then
            report WARN "$id" "$conf already contains different content; refusing to overwrite it."
            return
        fi
        if ! printf '%s\n' "$required" > "$conf"; then
            report FAIL "$id" "Could not write $conf."
            return
        fi
    fi

    if (( ${#loaded[@]} > 0 )); then
        for module in "${loaded[@]}"; do
            printf 'Action: unload %s\n' "$module"
            if ! modprobe -r "$module"; then
                report FAIL "$id" "Cannot unload $module; the running kernel remains exposed."
                return
            fi
        done
    fi

    # Only update initramfs if the modprobe configuration was written.
    if (( ${#missing[@]} > 0 )); then
        if ! command -v update-initramfs >/dev/null 2>&1; then
            report FAIL "$id" 'update-initramfs missing; boot persistence not verified.'
            return
        fi
        printf 'Action: regenerate initramfs for all installed kernels\n'
        if ! update-initramfs -u -k all; then
            report FAIL "$id" 'initramfs update failed; boot persistence not guaranteed.'
            return
        fi
    fi

    for module in esp4 esp6 rxrpc; do
        if module_loaded "$module" || ! module_blocked "$module"; then
            report FAIL "$id" "Post-action verification failed for $module."
            return
        fi
    done
    report FIXED "$id" 'Affected modules are unloaded and modprobe installation is blocked; initramfs updated if rules changed. Kernel remains unpatched.'
}

printf 'Server protection | mode=%s | host=%s\n' "$MODE" "$(hostname)"
check_dirty_frag

printf '\nSummary: OK/SKIP=%d FIXED=%d WARN=%d FAIL=%d\n' "$PASS" "$CHANGED" "$WARN" "$FAIL"
printf 'Note: Blocking modules is defense in depth, not a substitute for kernel security updates.\n'
(( FAIL == 0 && WARN == 0 ))
