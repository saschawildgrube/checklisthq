#!/usr/bin/env bash
# Reset all error.log files under the vhost directory.
# Usage: sudo /usr/local/bin/wdk-shell/resetlogs.sh
set -Eeuo pipefail
export PATH=/usr/sbin:/usr/bin:/sbin:/bin

if (( $# != 0 )); then
    echo 'This helper does not accept arguments.' >&2
    exit 2
fi

# Use descriptor-relative opens: a webspace may rename paths during the scan.
# Isolated Python ignores webspace modules and Python environment overrides.
exec /usr/bin/python3 -I - <<'PYTHON'
import os
import pwd
import stat
import sys

root = '/var/www/vhosts'
failed = False

def report_error(error):
    global failed
    failed = True
    print('Failed: {}'.format(error), file=sys.stderr)

def matches_domain_log(domain, metadata):
    # Validate a canonical Plesk log through protected directory descriptors.
    if domain in ('', '.', '..'):
        return False

    parent_fd = os.open('/', os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW)
    canonical_fd = None
    try:
        components = ['var', 'www', 'vhosts', 'system', domain, 'logs']
        for component in components:
            parent_stat = os.fstat(parent_fd)
            if parent_stat.st_uid != 0:
                return False
            if parent_stat.st_mode & 0o022:
                return False
            child_fd = os.open(
                component, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW,
                dir_fd=parent_fd)
            os.close(parent_fd)
            parent_fd = child_fd
        parent_stat = os.fstat(parent_fd)
        if parent_stat.st_uid != 0:
            # Only the final logs directory may belong to Plesk's admin user.
            # All ancestors above it still must be owned by root.
            try:
                plesk_admin_uid = pwd.getpwnam('psaadm').pw_uid
            except KeyError:
                return False
            if parent_stat.st_uid != plesk_admin_uid:
                return False
        if parent_stat.st_mode & 0o022:
            return False
        canonical_fd = os.open(
            'error_log', os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK,
            dir_fd=parent_fd)
        canonical = os.fstat(canonical_fd)
        if not stat.S_ISREG(canonical.st_mode):
            return False
        if canonical.st_uid != 0:
            return False
        if canonical.st_mode & 0o022:
            return False
        return (metadata.st_dev, metadata.st_ino) == (canonical.st_dev, canonical.st_ino)
    finally:
        if canonical_fd is not None:
            os.close(canonical_fd)
        os.close(parent_fd)

def matches_plesk_log(metadata):
    # A subscription can contain logs for several domains. Match the inode
    # against canonical logs instead of deriving a domain from the alias path.
    for domain in os.listdir(os.path.join(root, 'system')):
        try:
            if matches_domain_log(domain, metadata):
                return True
        except OSError:
            # Missing logs and symlink paths are not eligible canonical targets.
            continue
    return False

print('Searching for error.log files under {}'.format(root))
print('Skipping directories whose names start with httpdoc and symbolic links.')

for directory, subdirs, files, directory_fd in os.fwalk(
        root, topdown=True, onerror=report_error, follow_symlinks=False):
    subdirs[:] = [name for name in subdirs if not name.startswith('httpdoc')]
    if 'error.log' not in files:
        continue
    descriptor = None
    label = os.path.join(directory, 'error.log')
    try:
        # Do not truncate until the opened object has been checked.
        descriptor = os.open(
            'error.log', os.O_WRONLY | os.O_NOFOLLOW | os.O_NONBLOCK,
            dir_fd=directory_fd)
        metadata = os.fstat(descriptor)
        if not stat.S_ISREG(metadata.st_mode):
            report_error('Not a regular log file: {}'.format(label))
            continue
        if metadata.st_nlink != 1:
            if not matches_plesk_log(metadata):
                report_error('Hard link does not match a protected Plesk log: {}'.format(label))
                continue
        os.ftruncate(descriptor, 0)
        os.write(descriptor, b'\n')
        print('Reset: {}'.format(label))
    except OSError as error:
        report_error('{}: {}'.format(label, error))
    finally:
        if descriptor is not None:
            os.close(descriptor)

if failed:
    print('Scan finished with errors. Some files could not be reset.', file=sys.stderr)
    sys.exit(1)
print('Scan complete. All found error.log files were reset.')
PYTHON
