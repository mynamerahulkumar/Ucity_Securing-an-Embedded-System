#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STEP="$ROOT/starter/step6"
IMAGE="embedded-step6-client-test"

"$STEP/generate_certs.sh" >/tmp/update-certs.log
"$STEP/package_update.sh" >/tmp/update-package.log
docker build -t "$IMAGE" "$STEP/client" >/tmp/update-client-build.log

CONTAINER="update-verify-test"
docker rm -f "$CONTAINER" >/dev/null 2>&1 || true
docker run -d --name "$CONTAINER" "$IMAGE" sleep infinity >/dev/null

docker cp "$STEP/server/software_update.zip" "$CONTAINER":/tmp/software_update.zip
docker exec "$CONTAINER" bash -lc 'mkdir -p /tmp/valid && unzip -o /tmp/software_update.zip -d /tmp/valid >/dev/null'

expect_fail() {
  local label="$1"
  shift
  echo "TEST $label"
  if docker exec "$CONTAINER" /app/verify_update "$@"; then
    echo "Expected verification failure for $label" >&2
    exit 1
  fi
}

echo "TEST U1: valid update"
docker exec "$CONTAINER" /app/verify_update /tmp/valid /app/rootCA.crt > /tmp/u1.out
grep -q 'Update accepted' /tmp/u1.out

echo "TEST U2: modified software binary"
docker exec "$CONTAINER" bash -lc 'rm -rf /tmp/mod && cp -R /tmp/valid /tmp/mod && printf X >> /tmp/mod/software_update.bin'
expect_fail "modified binary" /tmp/mod /app/rootCA.crt

echo "TEST U3: invalid signature"
docker exec "$CONTAINER" bash -lc 'rm -rf /tmp/badsig && cp -R /tmp/valid /tmp/badsig && printf X >> /tmp/badsig/software_update.sig'
expect_fail "invalid signature" /tmp/badsig /app/rootCA.crt

echo "TEST U4: invalid software-update certificate"
docker exec "$CONTAINER" bash -lc 'rm -rf /tmp/badcert && cp -R /tmp/valid /tmp/badcert && echo not-a-cert > /tmp/badcert/software_update.crt'
expect_fail "invalid certificate" /tmp/badcert /app/rootCA.crt

echo "TEST U5: untrusted root CA"
docker exec "$CONTAINER" bash -lc 'openssl req -x509 -newkey rsa:2048 -keyout /tmp/other.key -out /tmp/otherCA.crt -days 1 -nodes -subj "/CN=Other CA" >/dev/null 2>&1'
expect_fail "untrusted CA" /tmp/valid /tmp/otherCA.crt

echo "TEST U6: incorrect checksum"
docker exec "$CONTAINER" bash -lc 'rm -rf /tmp/badsum && cp -R /tmp/valid /tmp/badsum && echo 0000000000000000000000000000000000000000000000000000000000000000 > /tmp/badsum/checksum.txt'
expect_fail "incorrect checksum" /tmp/badsum /app/rootCA.crt

echo "TEST U7: missing signature"
docker exec "$CONTAINER" bash -lc 'rm -rf /tmp/nosig && cp -R /tmp/valid /tmp/nosig && rm -f /tmp/nosig/software_update.sig'
expect_fail "missing signature" /tmp/nosig /app/rootCA.crt

echo "TEST U8: missing checksum"
docker exec "$CONTAINER" bash -lc 'rm -rf /tmp/nosum && cp -R /tmp/valid /tmp/nosum && rm -f /tmp/nosum/checksum.txt'
expect_fail "missing checksum" /tmp/nosum /app/rootCA.crt

echo "TEST U9: missing certificate"
docker exec "$CONTAINER" bash -lc 'rm -rf /tmp/nocert && cp -R /tmp/valid /tmp/nocert && rm -f /tmp/nocert/software_update.crt'
expect_fail "missing certificate" /tmp/nocert /app/rootCA.crt

echo "TEST U10: archive contains required files"
unzip -l "$STEP/server/software_update.zip" > /tmp/update-zip-list.txt
grep -q software_update.bin /tmp/update-zip-list.txt
grep -q software_update.sig /tmp/update-zip-list.txt
grep -q checksum.txt /tmp/update-zip-list.txt
grep -q software_update.crt /tmp/update-zip-list.txt

docker rm -f "$CONTAINER" >/dev/null
echo "All software update tests passed."
