#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMAGE="embedded-step3-test"
STEP="$ROOT/starter/step3"

docker build -t "$IMAGE" "$STEP" >/tmp/step3-build.log

run_login() {
  docker run --rm -i "$IMAGE" bash -lc "/app/generate_hashed_users >/dev/null && printf '%b' \"$1\" | /app/login" || true
}

echo "TEST P1: hashed_users.txt format and unique salts"
HASHES="$(docker run --rm "$IMAGE" bash -lc '/app/generate_hashed_users >/dev/null && cat /app/hashed_users.txt')"
echo "$HASHES"
echo "$HASHES" | grep -Eq '^user:[0-9a-f]{32}:[0-9a-f]{64}$'
echo "$HASHES" | grep -Eq '^admin:[0-9a-f]{32}:[0-9a-f]{64}$'
USER_SALT="$(echo "$HASHES" | awk -F: '/^user:/{print $2}')"
ADMIN_SALT="$(echo "$HASHES" | awk -F: '/^admin:/{print $2}')"
[[ "$USER_SALT" != "$ADMIN_SALT" ]]

echo "TEST P2: correct username and password"
run_login 'user\npassword\nexit\n' > /tmp/p2.out
grep -q 'Login successful!' /tmp/p2.out

echo "TEST P3: incorrect password"
run_login 'user\nwrong\n' > /tmp/p3.out
grep -q 'Login failed.' /tmp/p3.out

echo "TEST P4: unknown username"
run_login 'nobody\npassword\n' > /tmp/p4.out
grep -q 'Login failed.' /tmp/p4.out

echo "TEST P5: multiple users"
run_login 'admin\ns3CretP4ssword\nexit\n' > /tmp/p5a.out
grep -q 'Login successful!' /tmp/p5a.out
run_login 'superuser\nh4rdc0d3d\nexit\n' > /tmp/p5b.out
grep -q 'Login successful!' /tmp/p5b.out

echo "TEST P6: no hardcoded password remains in login.c"
! grep -q 'h4rdc0d3d' "$STEP/login.c"
! grep -q 'users.txt' "$STEP/login.c"

echo "TEST P7: missing credential file"
docker run --rm -i "$IMAGE" bash -lc 'rm -f /app/hashed_users.txt; printf "user\npassword\n" | /app/login || true' > /tmp/p7.out
grep -q 'Could not open credential store.' /tmp/p7.out

echo "TEST P8: malformed credential records are ignored"
docker run --rm -i "$IMAGE" bash -lc '/app/generate_hashed_users >/dev/null; echo "badline" >> /app/hashed_users.txt; printf "user\npassword\nexit\n" | /app/login' > /tmp/p8.out
grep -q 'Login successful!' /tmp/p8.out

echo "All password security tests passed."
