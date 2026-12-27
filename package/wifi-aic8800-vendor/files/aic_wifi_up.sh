#!/bin/sh
#
# aic_wifi_up.sh - bring up the AIC8800 vendor (veepai/rwnx 6.5.2.7) FullMAC
# interface and join the configured access point.
#
# The chip firmware does the association and DHCP itself; it reports the
# obtained IP/gateway/netmask through its indication messages, which we parse
# from the kernel log and apply to the virtual ethernet interface (vnet0).
#
# Credentials are read from /etc/wpa_supplicant.conf (ssid="..." / psk="...").

CONF=/etc/wpa_supplicant.conf
IFACE=vnet0
AICCMD=/usr/sbin/aiccmd
STATUS=/run/aic_wlan.status

log() { echo "aic_wifi: $*"; }

[ -x "$AICCMD" ] || { log "$AICCMD missing"; exit 1; }
[ -e /dev/aic_cdev ] || { log "no /dev/aic_cdev (driver not loaded)"; exit 1; }

ssid=$(sed -n 's/^[[:space:]]*ssid="\(.*\)"/\1/p' "$CONF" | head -1)
psk=$(sed -n 's/^[[:space:]]*psk="\(.*\)"/\1/p' "$CONF" | head -1)

if [ -z "$ssid" ]; then
	log "no SSID configured in $CONF"
	exit 1
fi

ip link set "$IFACE" up || { log "cannot bring $IFACE up"; exit 1; }

log "connecting to '$ssid'"
"$AICCMD" 14 "$ssid" "$psk" >/dev/null 2>&1

# Wait for the MCU association indication (usually < 5 s).
i=0
line=""
while [ $i -lt 20 ]; do
	i=$((i + 1))
	line=$(dmesg | grep "MCU-WLAN-INDICATE: connect" | tail -1)
	[ -n "$line" ] && break
	sleep 1
done
if [ -z "$line" ]; then
	log "association timeout"
	exit 1
fi

# The following kernel line carries: ip: a.b.c.d,  gw: a.b.c.d,  mk: a.b.c.d
ipline=$(dmesg | grep "ip: .*gw: .*mk:" | tail -1)
ipaddr=$(echo "$ipline" | sed -n 's/.*ip: \([0-9.]*\).*/\1/p')
gw=$(echo "$ipline" | sed -n 's/.*gw: \([0-9.]*\).*/\1/p')
mask=$(echo "$ipline" | sed -n 's/.*mk: \([0-9.]*\).*/\1/p')

if [ -z "$ipaddr" ]; then
	log "connected but no IP reported"
	exit 1
fi

prefix=24
case "$mask" in
	255.0.0.0)       prefix=8 ;;
	255.255.0.0)     prefix=16 ;;
	255.255.255.0)   prefix=24 ;;
esac

ip addr flush dev "$IFACE"
ip addr add "$ipaddr/$prefix" dev "$IFACE"
[ -n "$gw" ] && ip route replace default via "$gw" dev "$IFACE"

{
	echo "nameserver $gw"
	echo "nameserver 1.1.1.1"
} > /tmp/resolv.conf

echo "$ssid $ipaddr $gw $mask" > "$STATUS"
log "connected: $ipaddr/$prefix gw $gw"
