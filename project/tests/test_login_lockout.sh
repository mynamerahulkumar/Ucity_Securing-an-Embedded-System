#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMAGE="embedded-step4-test"
STEP="$ROOT/starter/step4"

docker build -t "$IMAGE" "$STEP" >/tmp/step4-lockout-build.log
CONTAINER="step4-lockout-test"
docker rm -f "$CONTAINER" >/dev/null 2>&1 || true
docker run -d --name "$CONTAINER" "$IMAGE" sleep infinity >/dev/null
docker exec "$CONTAINER" /app/generate_hashed_users >/dev/null

counter() {
  docker exec "$CONTAINER" bash -lc "awk -F: -v u=\"$1\" '\$1==u {print \$4}' /app/hashed_users.txt"
}

echo "TEST L1: first incorrect attempt sets counter to 1"
docker exec -i "$CONTAINER" bash -lc 'printf "user\nbad1\n" | /app/login' >/dev/null || true
[[ "$(counter user)" == "1" ]]

echo "TEST L2: second incorrect attempt sets counter to 2"
docker exec -i "$CONTAINER" bash -lc 'printf "user\nbad2\n" | /app/login' >/dev/null || true
[[ "$(counter user)" == "2" ]]

echo "TEST L3: third incorrect attempt locks the user"
docker exec -i "$CONTAINER" bash -lc 'printf "user\nbad3\n" | /app/login || true' > /tmp/l3.out
grep -q 'Account locked' /tmp/l3.out
[[ "$(counter user)" == "3" ]]

echo "TEST L4: attempt during lockout is rejected"
docker exec -i "$CONTAINER" bash -lc 'printf "user\npassword\nexit\n" | /app/login || true' > /tmp/l4.out
grep -q 'Account locked' /tmp/l4.out

echo "TEST L5: other users keep independent counters"
docker exec -i "$CONTAINER" bash -lc 'printf "admin\nbad\n" | /app/login' >/dev/null || true
[[ "$(counter admin)" == "1" ]]
[[ "$(counter user)" == "3" ]]

echo "TEST L6: lockout survives process restart"
docker exec -i "$CONTAINER" bash -lc 'printf "user\npassword\nexit\n" | /app/login || true' > /tmp/l6.out
grep -q 'Account locked' /tmp/l6.out

echo "TEST L7: authentication is permitted after 5 seconds and success resets counter"
sleep 6
docker exec -i "$CONTAINER" bash -lc 'printf "user\npassword\nexit\n" | /app/login' > /tmp/l7.out
grep -q 'Login successful!' /tmp/l7.out
[[ "$(counter user)" == "0" ]]

docker rm -f "$CONTAINER" >/dev/null
echo "All login lockout tests passed."
