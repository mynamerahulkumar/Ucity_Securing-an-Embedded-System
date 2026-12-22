#!/bin/bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")" && pwd)"
CERT_DIR="${ROOT_DIR}/certs"
SERVER_DIR="${ROOT_DIR}/server"
CLIENT_DIR="${ROOT_DIR}/client"

mkdir -p "${CERT_DIR}" "${SERVER_DIR}" "${CLIENT_DIR}"
cd "${CERT_DIR}"

echo "Generating root CA..."
openssl genrsa -out rootCA.key 4096
chmod 600 rootCA.key
openssl req -x509 -new -nodes -key rootCA.key -sha256 -days 3650 \
  -subj "/C=US/O=Embedded Security/CN=Embedded Root CA" \
  -out rootCA.crt

create_leaf() {
  local name="$1"
  local cn="$2"
  local extfile="$3"

  openssl genrsa -out "${name}.key" 2048
  chmod 600 "${name}.key"
  openssl req -new -key "${name}.key" -subj "/C=US/O=Embedded Security/CN=${cn}" -out "${name}.csr"
  openssl x509 -req -in "${name}.csr" -CA rootCA.crt -CAkey rootCA.key -CAcreateserial \
    -out "${name}.crt" -days 825 -sha256 -extfile "${extfile}"
}

cat > server.ext <<'EOF'
basicConstraints = CA:FALSE
keyUsage = digitalSignature, keyEncipherment
extendedKeyUsage = serverAuth
subjectAltName = DNS:server, DNS:localhost
EOF

cat > client.ext <<'EOF'
basicConstraints = CA:FALSE
keyUsage = digitalSignature, keyEncipherment
extendedKeyUsage = clientAuth
EOF

cat > software_update.ext <<'EOF'
basicConstraints = CA:FALSE
keyUsage = digitalSignature
extendedKeyUsage = codeSigning
EOF

echo "Generating server certificate..."
create_leaf server server server.ext

echo "Generating client certificate..."
create_leaf client client client.ext

echo "Generating software-update certificate..."
create_leaf software_update software_update software_update.ext

# Distribute only the files each role needs. The CA private key stays in certs/.
cp rootCA.crt server.crt server.key software_update.crt software_update.key "${SERVER_DIR}/"
cp rootCA.crt client.crt client.key "${CLIENT_DIR}/"

chmod 644 "${SERVER_DIR}/rootCA.crt" "${SERVER_DIR}/server.crt" "${CLIENT_DIR}/rootCA.crt" "${CLIENT_DIR}/client.crt"
chmod 600 "${SERVER_DIR}/server.key" "${SERVER_DIR}/software_update.key" "${CLIENT_DIR}/client.key"

echo "Certificates generated."
echo "CA private key remains in ${CERT_DIR}/rootCA.key and is not copied into client or server images."
