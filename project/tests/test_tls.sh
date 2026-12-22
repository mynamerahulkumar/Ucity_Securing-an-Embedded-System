#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STEP="$ROOT/starter/step6"
NET="embedded-test-net"
SERVER="tls-test-server"
CLIENT="tls-test-client"

"$STEP/generate_certs.sh" >/tmp/tls-certs.log
"$STEP/package_update.sh" >/tmp/tls-package.log

docker network rm "$NET" >/dev/null 2>&1 || true
docker network create "$NET" >/dev/null
docker build -t embedded-step6-server-test "$STEP/server" >/tmp/tls-server-build.log
docker build -t embedded-step6-client-test "$STEP/client" >/tmp/tls-client-build.log

docker rm -f "$SERVER" "$CLIENT" >/dev/null 2>&1 || true
docker run -d --name "$SERVER" --hostname server --network "$NET" embedded-step6-server-test >/dev/null
docker run -d --name "$CLIENT" --network "$NET" embedded-step6-client-test sleep infinity >/dev/null
sleep 2

echo "TEST T1: mutual TLS 1.3 client download and verification"
docker exec "$CLIENT" /app/client | tee /tmp/tls-client.out
grep -q 'TLSv1.3' /tmp/tls-client.out
grep -q 'Update accepted' /tmp/tls-client.out

echo "TEST T2: openssl s_client shows TLS 1.3 and verified server certificate"
docker exec "$CLIENT" sh -c 'echo | openssl s_client -connect server:8443 -servername server -CAfile rootCA.crt -cert client.crt -key client.key' > /tmp/tls-sclient.out
grep -q 'Protocol: TLSv1.3' /tmp/tls-sclient.out
grep -q 'Verify return code: 0 (ok)' /tmp/tls-sclient.out
grep -q 'CN=server' /tmp/tls-sclient.out

echo "TEST T3: CA private key is not present in client or server containers"
! docker exec "$CLIENT" test -f /app/rootCA.key
! docker exec "$SERVER" test -f /app/rootCA.key

echo "TEST T4: server rejects a client that presents no certificate"
docker exec "$CLIENT" sh -c 'echo | openssl s_client -connect server:8443 -servername server -CAfile rootCA.crt' >/tmp/tls-nocert.out 2>&1 || true
sleep 1
docker logs "$SERVER" 2>&1 | grep -q 'peer did not return a certificate'

docker rm -f "$SERVER" "$CLIENT" >/dev/null
docker network rm "$NET" >/dev/null
echo "All TLS tests passed."
