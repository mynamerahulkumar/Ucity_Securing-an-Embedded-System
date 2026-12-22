#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMAGE="embedded-step4-test"
STEP="$ROOT/starter/step4"

docker build -t "$IMAGE" "$STEP" >/tmp/step4-build.log

LONG="$(python3 - <<'PY'
print("A"*200)
PY
)"

echo "TEST B1: long username does not crash"
docker run --rm -i "$IMAGE" bash -lc "/app/generate_hashed_users >/dev/null; printf '%s\npassword\n' '$LONG' | /app/login || true" > /tmp/b1.out
grep -Eq 'Input is too long|Login failed' /tmp/b1.out

echo "TEST B2: long password does not crash"
docker run --rm -i "$IMAGE" bash -lc "/app/generate_hashed_users >/dev/null; printf 'user\n%s\n' '$LONG' | /app/login || true" > /tmp/b2.out
grep -Eq 'Input is too long|Login failed' /tmp/b2.out

echo "TEST B3: long command does not crash"
docker run --rm -i "$IMAGE" bash -lc "/app/generate_hashed_users >/dev/null; printf 'user\npassword\n%s\nexit\n' '$LONG' | /app/login" > /tmp/b3.out
grep -q 'Login successful!' /tmp/b3.out

echo "TEST B4: normal login still works"
docker run --rm -i "$IMAGE" bash -lc "/app/generate_hashed_users >/dev/null; printf 'user\npassword\nexit\n' | /app/login" > /tmp/b4.out
grep -q 'Login successful!' /tmp/b4.out

echo "TEST B5: unsafe scanf removed"
! grep -q 'scanf("%s"' "$STEP/login.c"
grep -q 'fgets' "$STEP/login.c"

echo "All buffer overflow tests passed."
