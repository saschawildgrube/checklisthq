#!/usr/bin/env bash
# Run all WDK server setup steps from this directory, in dependency order.
# Usage: sudo bash setup-all.sh
# Applies PHP-FPM settings to all eligible webspaces and restarts affected services.
# Stops on the first failure; completed steps are not rolled back.
set -Eeuo pipefail

if (( EUID != 0 )); then
    echo 'Run as root (sudo bash setup-all.sh).' >&2
    exit 1
fi

if (( $# != 0 )); then
    echo 'Usage: sudo bash setup-all.sh' >&2
    exit 2
fi

script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
scripts=(
    setup-wdk.sh
    setup-plesk-php-fpm.sh
)

# setup-wdk.sh installs helpers and configures sudo and PATH.
# Check every script before starting any configuration changes.
for script in "${scripts[@]}"; do
    if [[ ! -f $script_dir/$script ]]; then
        echo "Setup script not found: $script_dir/$script" >&2
        exit 1
    fi
    if [[ ! -r $script_dir/$script ]]; then
        echo "Setup script is not readable: $script_dir/$script" >&2
        exit 1
    fi
    "$BASH" -n "$script_dir/$script"
done

step=0
trap 'status=$?; printf "Setup failed during %s (exit %s). Completed steps were not rolled back.\n" "$script" "$status" >&2; exit "$status"' ERR
for script in "${scripts[@]}"; do
    step=$((step + 1))
    printf '\n[%s/%s] Running %s\n' "$step" "${#scripts[@]}" "$script"
    if [[ $script == setup-plesk-php-fpm.sh ]]; then
        "$BASH" "$script_dir/$script" --all
    else
        "$BASH" "$script_dir/$script"
    fi
done
trap - ERR

printf '\nAll setup steps completed successfully.\n'
echo 'For the updated PATH in your current login shell, run: . /etc/profile.d/wdk-shell.sh'
