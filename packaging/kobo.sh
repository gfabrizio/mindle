#!/bin/sh
# Run from NickelMenu on an already configured Kobo. Do not modify system files.
set -eu
cd /mnt/onboard/.adds/mindle
umask 077
exec >last-run.log 2>&1
# The user partition may be mounted noexec.
work=$(mktemp -d /tmp/mindle.XXXXXX)
cleanup() {
    rm -f "$work/mindle"
    rmdir "$work"
}
trap cleanup EXIT
trap 'exit 1' INT TERM HUP
cp mindle-kobo "$work/mindle"
chmod 700 "$work/mindle"
sleep 1
"$work/mindle" --touch
