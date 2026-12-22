#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMAGE="embedded-step5-test"
STEP="$ROOT/starter/step5"
CONTAINER="step5-hardening-test"

docker build -t "$IMAGE" "$STEP" >/tmp/step5-build.log
docker rm -f "$CONTAINER" >/dev/null 2>&1 || true
docker run -d --name "$CONTAINER" "$IMAGE" sleep infinity >/dev/null
sleep 1

echo "TEST H1: legacy ports are closed"
SCAN="$(docker exec "$CONTAINER" nmap -sT -p 21,23,513 localhost)"
echo "$SCAN"
echo "$SCAN" | grep -q '21/tcp  closed'
echo "$SCAN" | grep -q '23/tcp  closed'
echo "$SCAN" | grep -q '513/tcp closed'

echo "TEST H2: no listeners reported by netstat"
LISTEN="$(docker exec "$CONTAINER" netstat -tulpn || true)"
echo "$LISTEN"
! echo "$LISTEN" | grep -Eq ':21|:23|:513'

echo "TEST H3: service configs are disabled"
docker exec "$CONTAINER" grep -q 'disable = yes' /etc/xinetd.d/telnet
docker exec "$CONTAINER" grep -q 'disable = yes' /etc/xinetd.d/ftp
docker exec "$CONTAINER" grep -q 'disable = yes' /etc/xinetd.d/rlogin

echo "TEST H4: login still works"
docker exec -i "$CONTAINER" bash -lc '/app/generate_hashed_users >/dev/null; printf "user\npassword\nexit\n" | /app/login' > /tmp/h4.out
grep -q 'Login successful!' /tmp/h4.out

echo "TEST H5: unnecessary code removed"
! grep -Eq 'debug_mode|check_sensors|compare_values|h4rdc0d3d|scanf\("%s"' "$STEP/login.c"

docker rm -f "$CONTAINER" >/dev/null
echo "All service hardening tests passed."
