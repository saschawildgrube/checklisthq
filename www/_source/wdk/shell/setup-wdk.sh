#!/usr/bin/env bash
# Install WDK shell helpers and configure PATH/sudo. Run as root.
# From the directory containing this script: select that directory as source.
# From anywhere else (including cron): refresh from the saved source directory.
# Root trusts the source contents. PHP-FPM must not be able to modify them.
set -Eeuo pipefail
export PATH=/usr/sbin:/usr/bin:/sbin:/bin
export LC_ALL=C

if (( EUID != 0 )); then
    echo 'Run as root: bash setup-wdk.sh' >&2
    exit 1
fi
if (( $# != 0 )); then
    echo 'Usage: bash setup-wdk.sh (no arguments)' >&2
    exit 2
fi
for tool in plesk visudo flock install cp find stat mktemp mv chmod chown id; do
    if ! command -v "$tool" >/dev/null; then
        echo "Required command not found: $tool" >&2
        exit 1
    fi
done
if [[ ! -x /usr/bin/python3 ]]; then
    echo 'The resetlogs helper requires /usr/bin/python3.' >&2
    exit 1
fi

install_dir=/usr/local/bin/wdk-shell
source_file=/etc/wdk-shell-source
profile_file=/etc/profile.d/wdk-shell.sh
sudoers_file=/etc/sudoers.d/wdk
legacy_file=/etc/sudoers.d/wdk-shell
helper=$install_dir/resetlogs.sh

# Serialize manual and scheduled runs. Do not execute code from the saved file.
exec 9>/run/lock/wdk-setup.lock
flock -n 9 || { echo 'Another WDK setup is running.' >&2; exit 1; }
script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
current_dir=$(pwd -P)
if [[ $current_dir == "$script_dir" ]]; then
    if [[ $script_dir != "$install_dir" ]]; then
        shell_folder=$script_dir
    fi
fi
if [[ -z ${shell_folder:-} ]]; then
    if [[ ! -f $source_file ]]; then
        echo 'No WDK source configured. First run setup-wdk.sh from its source folder.' >&2
        exit 1
    fi
    shell_folder=$(cat -- "$source_file")
fi
if [[ ! -d $shell_folder ]]; then
    echo "Configured source directory is missing: $shell_folder" >&2
    exit 1
fi
shell_folder=$(cd -- "$shell_folder" && pwd -P)
if [[ $shell_folder == "$install_dir" ]]; then
    echo 'The installed bin folder cannot be selected as its own source.' >&2
    exit 1
fi
if [[ ! $shell_folder =~ ^/[a-zA-Z0-9_./-]+$ ]]; then
    echo "Unsupported source path: $shell_folder" >&2
    exit 1
fi
printf 'WDK source: %s\n' "$shell_folder"

for protected_path in / /usr /usr/local /usr/local/bin /etc /etc/profile.d /etc/sudoers.d; do
    if [[ -L $protected_path ]]; then
        echo "Refusing a symbolic-link destination ancestor: $protected_path" >&2
        exit 1
    fi
    if [[ $(stat -c %u "$protected_path") != 0 ]]; then
        echo "Destination ancestor must be root-owned: $protected_path" >&2
        exit 1
    fi
    mode=$(stat -c %a "$protected_path")
    if (( (8#$mode & 0022) != 0 )); then
        echo "Destination ancestor is group/world writable: $protected_path" >&2
        exit 1
    fi
done
for target in "$install_dir" "$source_file" "$profile_file" "$sudoers_file" "$legacy_file"; do
    if [[ -L $target ]]; then
        echo "Refusing a symbolic-link destination: $target" >&2
        exit 1
    fi
done

# Plesk's hosting records associate webspaces with their Linux system users.
# DISTINCT also handles additional domains sharing the same system user.
# DNS-only domains and aliases have no hosting user and are excluded by the join.
# Reference: https://support.plesk.com/hc/en-us/articles/12377536486423
inventory=$(plesk db -N -B -e '
SELECT DISTINCT su.login
FROM domains AS d
JOIN hosting AS h ON h.dom_id = d.id
JOIN sys_users AS su ON su.id = h.sys_user_id
ORDER BY su.login
')

users=()
while IFS= read -r username; do
    if [[ -z $username ]]; then
        continue
    fi
    # Accept plain Linux usernames only; reject sudoers syntax and SQL diagnostics.
    if [[ ! $username =~ ^[a-zA-Z_][a-zA-Z0-9_.-]*\$?$ ]]; then
        echo "Unsupported system username: $username; configuration unchanged." >&2
        exit 1
    fi
    if ! user_id=$(id -u -- "$username"); then
        echo "Configured webspace user does not exist: $username" >&2
        exit 1
    fi
    if [[ $user_id == 0 ]]; then
        echo "Refusing a root account as a webspace user: $username" >&2
        exit 1
    fi
    users+=("$username")
done <<< "$inventory"

if (( ${#users[@]} == 0 )); then
    echo 'No configured webspace system users found; configuration unchanged.' >&2
    exit 1
fi


# Stage only shell scripts, including setup-wdk.sh itself, without following links.
work_dir=$(mktemp -d /usr/local/bin/.wdk-setup.XXXXXX)
cleanup()
{
    result=$?
    if [[ -d $work_dir/previous ]]; then
        if [[ ! -e $install_dir ]]; then
            mv -T -- "$work_dir/previous" "$install_dir"
        fi
    fi
    rm -rf -- "$work_dir"
    exit "$result"
}
trap cleanup EXIT
mkdir "$work_dir/shell"
shopt -s nullglob
scripts=("$shell_folder"/*.sh)
for script in "${scripts[@]}"; do
    if [[ -L $script ]]; then
        echo "Refusing a source script symlink: $script" >&2
        exit 1
    fi
    if [[ ! -f $script ]]; then
        echo "Not a regular shell script: $script" >&2
        exit 1
    fi
    cp --no-dereference -- "$script" "$work_dir/shell/"
done
for required_script in resetlogs.sh setup-wdk.sh; do
    if [[ ! -f $work_dir/shell/$required_script ]]; then
        echo "Required script missing: $shell_folder/$required_script" >&2
        exit 1
    fi
done
unsupported=$(find "$work_dir/shell" ! -type d ! -type f -print)
if [[ -n $unsupported ]]; then
    echo 'Source changed during copying or contains unsupported files.' >&2
    exit 1
fi
chown -R root:root "$work_dir/shell"
chmod 0755 "$work_dir/shell"
for script in "$work_dir/shell"/*.sh; do
    # Windows uploads may contain CRLF. Normalize only the staged copy.
    /usr/bin/python3 - "$script" <<'PYTHON'
import pathlib
import sys

path = pathlib.Path(sys.argv[1])
content = path.read_bytes()
path.write_bytes(content.replace(b'\r\n', b'\n'))
PYTHON
    chmod 0755 "$script"
    "$BASH" -n "$script"
done
visudo -c
sudo_temp=$work_dir/sudoers
{
    printf '# Managed by WDK shell/setup-wdk.sh. Do not edit manually.\n'
    printf 'User_Alias WDK_USERS = '
    separator=''
    for username in "${users[@]}"; do
        printf '%s%s' "$separator" "$username"
        separator=', '
    done
    printf '\n'
    printf '%s\n' \
        'WDK_USERS ALL=(ALL) NOPASSWD: /usr/bin/ipcs' \
        'WDK_USERS ALL=(ALL) NOPASSWD: /var/qmail/bin/qmail-qstat' \
        'WDK_USERS ALL=(ALL) NOPASSWD: /usr/bin/openssl version -a' \
        'WDK_USERS ALL=(ALL) NOPASSWD: /bin/ls -1 /core.*' \
        'WDK_USERS ALL=(ALL) NOPASSWD: /sbin/iptables'
    # Empty quoted arguments mean the helper may only be invoked without arguments.
    printf 'Cmnd_Alias WDK_RESETLOGS = %s ""\n' "$helper"
    printf '%s\n' \
        'Defaults!WDK_RESETLOGS secure_path="/usr/sbin:/usr/bin:/sbin:/bin"' \
        'WDK_USERS ALL=(root) NOPASSWD: WDK_RESETLOGS'
} > "$sudo_temp"

chown root:root "$sudo_temp"
chmod 0440 "$sudo_temp"
visudo -cf "$sudo_temp"


# POSIX syntax: /etc/profile.d files may also be loaded by shells other than Bash.
# Strip all previous server-vhost WDK shell entries, then append exactly one.
configuration=$(cat <<'PROFILE'
# Managed by WDK shell/setup-wdk.sh. Re-running setup replaces this file.
_wdk_remaining=${PATH-}
_wdk_clean=
_wdk_separator=
while :; do
    _wdk_entry=${_wdk_remaining%%:*}
    case "$_wdk_entry" in
        */*.server.*/wdk/shell|*/*.server.*/wdk/shell/|/usr/local/bin/wdk-shell|/usr/local/bin/wdk-shell/)
            ;;
        *)
            _wdk_clean=${_wdk_clean}${_wdk_separator}${_wdk_entry}
            _wdk_separator=:
            ;;
    esac
    case "$_wdk_remaining" in
        *:*) _wdk_remaining=${_wdk_remaining#*:} ;;
        *) break ;;
    esac
done
PROFILE
)
configuration+=$'\n'
configuration+="PATH=\${_wdk_clean}\${_wdk_separator}'$install_dir'"
configuration+=$'\nexport PATH\nunset _wdk_remaining _wdk_clean _wdk_separator _wdk_entry'


# Validate all generated configuration before changing the active installation.
printf '%s\n' "$configuration" > "$work_dir/profile"
printf '%s\n' "$shell_folder" > "$work_dir/source"
printf '# Managed by setup-wdk.sh; helper rules are in /etc/sudoers.d/wdk.\n' > "$work_dir/legacy"
chmod 0440 "$work_dir/legacy"
visudo -cf "$work_dir/legacy"

if [[ -e $install_dir ]]; then
    mv -T -- "$install_dir" "$work_dir/previous"
fi
mv -T -- "$work_dir/shell" "$install_dir"
# install uses root-owned destinations. These files are never sourced from PHP.
install -o root -g root -m 0440 "$sudo_temp" "$sudoers_file"
install -o root -g root -m 0440 "$work_dir/legacy" "$legacy_file"
install -o root -g root -m 0644 "$work_dir/profile" "$profile_file"
install -o root -g root -m 0600 "$work_dir/source" "$source_file"

printf 'Installed WDK scripts from %s into %s\n' "$shell_folder" "$install_dir"
printf 'Configured webspace users:'
printf ' %s' "${users[@]}"
printf '\n'
echo 'To refresh the PATH in your current shell: . /etc/profile.d/wdk-shell.sh'
