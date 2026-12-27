#!/bin/sh
# For Kindles that already support native scriptlets.
set -eu
cd /mnt/us/mindle
umask 077
exec >last-run.log 2>&1
work=$(mktemp -d /tmp/mindle.XXXXXX)
cleanup() {
    rm -f "$work/mindle"
    rmdir "$work"
}
trap cleanup EXIT
trap 'exit 1' INT TERM HUP
cp mindle-kindle "$work/mindle"
chmod 700 "$work/mindle"
sleep 1
"$work/mindle" --touch
