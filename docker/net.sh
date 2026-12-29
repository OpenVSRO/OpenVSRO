#!/bin/bash
# The "net" service: the network all the servers share. It gives them the addresses the
# certification database has for this machine, and leads the SQL Server ports to the database.
set -euo pipefail

die() { echo "net: $*" >&2; exit 1; }

: "${PUBLIC_IP:?PUBLIC_IP is not set (docker/.env)}"
: "${DB_HOST:?DB_HOST is not set (docker/.env)}"
DB_PORT=${DB_PORT:-1433}
PRIVATE_IP=${PRIVATE_IP:-$PUBLIC_IP}

address=$(getent ahostsv4 "$DB_HOST" | awk 'NR == 1 { print $1 }') || true
[[ -n $address ]] || die "DB_HOST $DB_HOST has no IPv4 address"
case $address in
    "$PUBLIC_IP" | "$PRIVATE_IP" | "${PEER_IP:-}" | 127.*)
        die "DB_HOST $DB_HOST is this machine: use host.docker.internal" ;;
esac

for ip in "$PUBLIC_IP" "$PRIVATE_IP"; do
    [[ $ip == 127.* ]] || ip address replace "$ip/32" dev lo
done

# The other machine of the farm is the other "net" container. It answers on the Docker network for
# its address; "src" because the servers know each other by these addresses.
if [[ -n ${PEER_IP:-} ]]; then
    device=$(ip -4 route show default | awk '{ print $5; exit }')
    ip route replace "$PEER_IP/32" dev "$device" src "$PRIVATE_IP"
fi

# SERVER=. and SERVER=(local). All the containers have this hosts file.
grep -qF "(local)" /etc/hosts || echo "127.0.0.1 . (local)" >> /etc/hosts

# UDP 1434 answers for the SQL Server Browser: HOST\INSTANCE of a connection string works too.
socat UDP4-RECVFROM:1434,fork,reuseaddr EXEC:/usr/local/bin/sqlbrowser.sh &
socat TCP4-LISTEN:1433,fork,reuseaddr,nodelay,keepalive,backlog=256 \
      "TCP4:$address:$DB_PORT,nodelay,keepalive,connect-timeout=10" &
trap 'kill $(jobs -p) 2>/dev/null; exit 0' TERM INT

if timeout 5 bash -c "exec 3<>/dev/tcp/$address/$DB_PORT" 2>/dev/null; then
    echo "net: $PUBLIC_IP / $PRIVATE_IP; the database is at $DB_HOST:$DB_PORT"
else
    echo "net: WARNING: nothing answers at $DB_HOST:$DB_PORT (TCP/IP of the SQL Server, firewall?)" >&2
fi
touch /tmp/ready
wait -n
die "a forwarder ended"
