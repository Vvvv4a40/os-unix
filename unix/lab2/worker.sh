#!/bin/sh
set -e

IFS= read -r worker_id < /proc/sys/kernel/random/uuid
sequence=1
owned=

# Keep the synchronization file in place so every worker locks the same inode.
exec 9>>.lock

cleanup() {
    trap '' HUP INT TERM
    if [ -n "$owned" ]; then
        flock -x 9
        rm -f "$owned"
    fi
}

trap cleanup 0
trap 'exit 129' HUP
trap 'exit 130' INT
trap 'exit 143' TERM

while :; do
    flock -x 9
    number=1
    while :; do
        case $number in
            ?) name=00$number ;;
            ??) name=0$number ;;
            *) name=$number ;;
        esac
        if [ ! -e "$name" ] && [ ! -L "$name" ]; then
            break
        fi
        number=$((number + 1))
    done
    owned=$name
    printf '%s %s\n' "$worker_id" "$sequence" > "$owned"
    flock -u 9
    printf 'created %s %s %s\n' "$name" "$worker_id" "$sequence"

    sleep 1
    flock -x 9
    rm "$owned"
    owned=
    flock -u 9
    printf 'removed %s %s %s\n' "$name" "$worker_id" "$sequence"

    sleep 1
    sequence=$((sequence + 1))
done
