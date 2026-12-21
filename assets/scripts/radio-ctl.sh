#!/bin/sh
# Threat Matrix radio/device control script.
# One place for every on/off/status action exposed in the Controls category.
export PATH="$PATH:/usr/local/sbin:/usr/sbin:/sbin"

uplink_iface() {
    U=$(ip route show default 2>/dev/null | awk '{print $5; exit}')
    [ -n "$U" ] || U=wlan0
    echo "$U"
}

dedicated_iface() {
    UP=$(ip route show default 2>/dev/null | awk '{print $5; exit}')
    for d in /sys/class/net/*; do
        n=${d##*/}
        case "$n" in
            *mon) continue ;;
        esac
        [ "$n" = "$UP" ] && continue
        [ -e "$d/wireless" ] || [ -e "$d/phy80211" ] || continue
        echo "$n"
        return 0
    done
    return 1
}

monitor_iface() {
    IF="$1"
    [ -n "$IF" ] || return 1
    for m in "${IF}mon" "$IF"; do
        [ -d "/sys/class/net/$m" ] || continue
        if timeout 5 iw dev "$m" info 2>/dev/null | grep -q "type monitor"; then
            echo "$m"
            return 0
        fi
    done
    return 1
}

status_all() {
    echo "== Uplink =="
    U=$(uplink_iface)
    echo "default-route: $U"
    [ -d "/sys/class/net/$U" ] && cat "/sys/class/net/$U/operstate" 2>/dev/null
    echo
    echo "== Wi-Fi interfaces =="
    iw dev 2>/dev/null | grep -E "Interface|type|channel|addr" || echo "none"
    echo
    echo "== Net links =="
    for d in /sys/class/net/*; do
        n=${d##*/}
        [ "$n" = "lo" ] && continue
        printf '%-10s %-8s %s\n' "$n" "$(cat "$d/operstate" 2>/dev/null)" "$(cat "$d/address" 2>/dev/null)"
    done
    echo
    echo "== rfkill =="
    rfkill list 2>/dev/null || echo "rfkill missing"
    echo
    echo "== Bluetooth =="
    if command -v hciconfig >/dev/null 2>&1; then
        hciconfig hci0 2>/dev/null | head -8 || true
    else
        echo "hciconfig missing"
    fi
    echo
    echo "== USB wifi =="
    lsusb 2>/dev/null | grep -Ei "wireless|realtek|ralink|802.11|alfa" || echo "none detected"
}

monitor_on() {
    IF=$(dedicated_iface) || { echo "No dedicated (non-uplink) Wi-Fi radio found; attach wlan1/dongle."; exit 1; }
    rfkill unblock wifi 2>/dev/null || true
    echo "Interface: $IF"
    ip link set "$IF" up 2>/dev/null || true
    timeout 10 airmon-ng start "$IF" 2>&1 || true
    M=$(monitor_iface "$IF") || { echo "Monitor mode failed on $IF"; exit 1; }
    ip link set "$M" up 2>/dev/null || true
    echo "Monitor interface: $M"
    iw dev "$M" info 2>&1 | grep -E "Interface|type|channel"
}

monitor_off() {
    IF=$(dedicated_iface) || true
    if [ -n "$IF" ]; then
        timeout 10 airmon-ng stop "$IF" >/dev/null 2>&1 || true
        [ -d "/sys/class/net/${IF}mon" ] && ip link del "${IF}mon" 2>/dev/null
        timeout 10 airmon-ng stop "${IF}mon" >/dev/null 2>&1 || true
        ip link set "$IF" up 2>/dev/null || true
        echo "Restored $IF to managed"
    fi
    for m in mon0 mon1; do
        if [ -d "/sys/class/net/$m" ]; then
            ip link del "$m" 2>/dev/null || true
            echo "Removed $m"
        fi
    done
    iw dev 2>/dev/null | grep -E "Interface|type|channel" || true
}

wifi_adapter_on() {
    IF=$(dedicated_iface) || { echo "No dedicated (non-uplink) Wi-Fi radio found."; exit 1; }
    rfkill unblock wifi 2>/dev/null || true
    ip link set "$IF" up 2>/dev/null || true
    echo "Wi-Fi adapter ON: $IF"
    iw dev "$IF" info 2>&1 | grep -E "Interface|type|channel|txpower"
}

wifi_adapter_off() {
    IF=$(dedicated_iface) || { echo "No dedicated (non-uplink) Wi-Fi radio found."; exit 1; }
    monitor_off >/dev/null 2>&1 || true
    ip link set "$IF" down 2>/dev/null || true
    echo "Wi-Fi adapter OFF: $IF"
    iw dev "$IF" info 2>&1 | grep -E "Interface|type" || true
}

wifi_adapter_reset() {
    IF=$(dedicated_iface) || { echo "No dedicated (non-uplink) Wi-Fi radio found."; exit 1; }
    monitor_off >/dev/null 2>&1 || true
    ip link set "$IF" down 2>/dev/null || true
    sleep 0.5
    rfkill unblock wifi 2>/dev/null || true
    ip link set "$IF" up 2>/dev/null || true
    echo "Wi-Fi adapter reset: $IF"
    iw dev "$IF" info 2>&1 | grep -E "Interface|type|channel" || true
}

uplink_on() {
    U=$(uplink_iface)
    ip link set "$U" up 2>/dev/null || { echo "Could not bring $U up"; exit 1; }
    echo "Uplink ON: $U"
    iw dev "$U" info 2>&1 | grep -E "Interface|type|channel" || true
}

uplink_off() {
    U=$(uplink_iface)
    echo "Uplink OFF: $U (SSH/Tailscale/network will drop until restored)"
    ip link set "$U" down 2>/dev/null || { echo "Could not bring $U down"; exit 1; }
}

wifi_rfkill_on() {
    rfkill unblock wifi 2>/dev/null || true
    echo "Wi-Fi rfkill unblocked"
    rfkill list wifi 2>/dev/null || true
}

wifi_rfkill_off() {
    rfkill block wifi 2>/dev/null || true
    echo "Wi-Fi rfkill blocked"
    rfkill list wifi 2>/dev/null || true
}

bt_on() {
    rfkill unblock bluetooth 2>/dev/null || true
    systemctl start bluetooth 2>/dev/null || true
    hciconfig hci0 up 2>/dev/null || true
    btmgmt power on 2>&1 || true
    btmgmt le on 2>&1 || true
    echo "Bluetooth ON"
    hciconfig hci0 2>/dev/null | head -8 || true
    btmgmt info 2>&1 | head -8 || true
}

bt_off() {
    btmgmt le off 2>&1 || true
    btmgmt power off 2>&1 || true
    hciconfig hci0 down 2>/dev/null || true
    rfkill block bluetooth 2>/dev/null || true
    echo "Bluetooth OFF"
    rfkill list bluetooth 2>/dev/null || true
}

all_on() {
    echo "== ALL RADIOS ON =="
    rfkill unblock all 2>/dev/null || true
    wifi_adapter_on || true
    uplink_on || true
    bt_on || true
    echo
    status_all
}

all_off() {
    echo "== ALL RADIOS OFF (network/Bluetooth drop until restored) =="
    bt_off || true
    IF=$(dedicated_iface 2>/dev/null || true)
    [ -n "$IF" ] && wifi_adapter_off || true
    uplink_off || true
    rfkill block all 2>/dev/null || true
    echo "Done. Use Controls > All radios ON to restore."
}

restore_uplink() {
    UP="$1"; SSID="$2"
    timeout 10 airmon-ng stop "${UP}mon" >/dev/null 2>&1 || true
    [ -d "/sys/class/net/${UP}mon" ] && ip link del "${UP}mon" 2>/dev/null
    timeout 10 airmon-ng stop "$UP" >/dev/null 2>&1 || true
    ip link set "$UP" up 2>/dev/null || true
    if [ -n "$SSID" ]; then
        nmcli device set "$UP" managed yes >/dev/null 2>&1 || true
        i=0
        while [ $i -lt 20 ]; do
            STATE=$(nmcli -t -f STATE device 2>/dev/null)
            [ "$STATE" = "connected" ] && break
            nmcli connection up "$SSID" >/dev/null 2>&1 || true
            sleep 0.5
            i=$((i+1))
        done
        STATE=$(nmcli -t -f STATE device 2>/dev/null)
        echo "Restored $UP to managed, network: $STATE"
    else
        echo "Restored $UP to managed"
    fi
}

attack() {
    # attack <seconds> <cmd...>
    # Temporarily drops the uplink Wi-Fi into monitor mode, runs cmd under
    # timeout, then ALWAYS restores managed mode + reconnects (trap EXIT).
    DUR="$1"; shift
    [ -n "$DUR" ] || { echo "usage: radio-ctl.sh attack <seconds> <cmd...>"; exit 2; }
    UP=$(nmcli -t -f DEVICE,TYPE,STATE device 2>/dev/null | awk -F: '$2=="wifi" && $3=="connected"{print $1; exit}')
    [ -n "$UP" ] || UP=$(iw dev 2>/dev/null | awk '/Interface/{print $2; exit}')
    [ -n "$UP" ] || UP=$(dedicated_iface 2>/dev/null || true)
    [ -n "$UP" ] || { echo "No Wi-Fi interface to attack from."; exit 1; }
    SSID=$(nmcli -t -f ACTIVE,SSID device 2>/dev/null | awk -F: '$1=="yes"{print $2; exit}')
    trap 'restore_uplink "$UP" "$SSID"' EXIT INT TERM
    rfkill unblock wifi 2>/dev/null || true
    echo "Dropping $UP into monitor mode${SSID:+ (SSID $SSID saved, auto-restore in ${DUR}s)}"
    ip link set "$UP" down 2>/dev/null || true
    iw dev "$UP" interface add "${UP}mon" type monitor >/dev/null 2>&1 || true
    M=$(monitor_iface "$UP") || M="${UP}mon"
    ip link set "$M" up 2>/dev/null || true
    iw dev "$M" info 2>/dev/null | grep -E "Interface|type|channel" || true
    if [ $# -gt 0 ]; then
        timeout "$DUR" sh -c "$*"
        echo "Attack window closed."
    fi
}
cleanup_jobs() {
    echo "== Stopping recorded Threat Matrix jobs =="
    uid="${SUDO_UID:-$(id -u)}"
    home="$(getent passwd "$uid" 2>/dev/null | cut -d: -f6)"
    [ -n "$home" ] || home="$HOME"
    jdir="$home/.local/share/threatmatrix/jobs"
    stopped=0
    for f in "$jdir"/*.job; do
        [ -e "$f" ] || continue
        pid=$(sed -n 's/^pid=//p' "$f" | head -1)
        start=$(sed -n 's/^starttime=//p' "$f" | head -1)
        case "$pid" in
            ''|*[!0-9]*) rm -f "$f"; continue ;;
        esac
        if [ ! -r "/proc/$pid/stat" ]; then
            rm -f "$f"
            continue
        fi
        cur=$(awk '{ s=$0; sub(/^.*\) /,"",s); n=split(s,a," "); print a[20] }' "/proc/$pid/stat" 2>/dev/null)
        if [ -n "$start" ] && [ "$cur" = "$start" ]; then
            kill -s TERM -- "-$pid" 2>/dev/null || kill -s TERM "$pid" 2>/dev/null || true
            sleep 0.3
            kill -s KILL -- "-$pid" 2>/dev/null || kill -s KILL "$pid" 2>/dev/null || true
            echo "stopped pid $pid"
            stopped=$((stopped+1))
        fi
        rm -f "$f"
    done
    [ "$stopped" -gt 0 ] || echo "no tracked jobs running"
    monitor_off >/dev/null 2>&1 || true
    echo "Cleanup done"
}

case "${1:-status}" in
    status) status_all ;;
    monitor-on) monitor_on ;;
    monitor-off) monitor_off ;;
    wifi-adapter-on) wifi_adapter_on ;;
    wifi-adapter-off) wifi_adapter_off ;;
    wifi-adapter-reset) wifi_adapter_reset ;;
    uplink-on) uplink_on ;;
    uplink-off) uplink_off ;;
    wifi-rfkill-on) wifi_rfkill_on ;;
    wifi-rfkill-off) wifi_rfkill_off ;;
    bt-on) bt_on ;;
    bt-off) bt_off ;;
    all-on) all_on ;;
    all-off) all_off ;;
    cleanup-jobs) cleanup_jobs ;;
    attack) shift; attack "$@" ;;
    *)
        echo "Usage: radio-ctl.sh {status|monitor-on|monitor-off|wifi-adapter-on|wifi-adapter-off|wifi-adapter-reset|uplink-on|uplink-off|wifi-rfkill-on|wifi-rfkill-off|bt-on|bt-off|all-on|all-off|cleanup-jobs}"
        exit 2
        ;;
esac
