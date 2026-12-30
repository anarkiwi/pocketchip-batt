#!/bin/sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export POCKETCHIP_BATT_DIR="$tmp" POCKETCHIP_BATT_SYSFS="$tmp"
unset POCKETCHIP_BATT_PERIOD_MS
bat=$tmp/axp20x-battery
mkdir "$bat"
check() {
    printf '%s\n' "$1" > "$bat/voltage_now"
    printf '%s\n' "$2" > "$bat/status"
    printf '%s\n' "$3" > "$bat/present"
    actual=$(./test-alerts --monitor)
    if [ "$actual" != "$4" ]; then
        echo "Unexpected actions [$actual] for $*" >&2
        exit 1
    fi
    echo "ok   voltage $1, status $2, present $3"
}
check 3475000 Discharging 1 ' --no-block start pocketchip-alert@15.service'
check 3300000 Discharging 1 ' --no-block start pocketchip-alert@5.service'
check 3299000 Discharging 1 ' --no-block start pocketchip-alert@critical.service
 --no-block poweroff'
check 3299000 Charging 1 ''
check 3299000 'Not charging' 1 ''
check 3299000 Discharging 0 ''
check 3299000 Unknown 1 ''
check invalid Discharging 1 ''
