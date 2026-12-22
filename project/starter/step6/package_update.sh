#!/bin/bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")" && pwd)"
SERVER_DIR="${ROOT_DIR}/server"
WORK_DIR="${SERVER_DIR}/update_package"

if [[ ! -f "${SERVER_DIR}/software_update.bin" ]]; then
  echo "Missing ${SERVER_DIR}/software_update.bin" >&2
  exit 1
fi
if [[ ! -f "${SERVER_DIR}/software_update.key" || ! -f "${SERVER_DIR}/software_update.crt" ]]; then
  echo "Generate certificates first with ./generate_certs.sh" >&2
  exit 1
fi

rm -rf "${WORK_DIR}"
mkdir -p "${WORK_DIR}"
cp "${SERVER_DIR}/software_update.bin" "${WORK_DIR}/"
cp "${SERVER_DIR}/software_update.crt" "${WORK_DIR}/"

# SHA-256 checksum of the software binary.
sha256sum "${WORK_DIR}/software_update.bin" | awk '{print $1}' > "${WORK_DIR}/checksum.txt"

# Digital signature over the software binary.
openssl dgst -sha256 -sign "${SERVER_DIR}/software_update.key" \
  -out "${WORK_DIR}/software_update.sig" "${WORK_DIR}/software_update.bin"

rm -f "${SERVER_DIR}/software_update.zip"
(
  cd "${WORK_DIR}"
  zip -q "${SERVER_DIR}/software_update.zip" \
    software_update.bin software_update.sig checksum.txt software_update.crt
)

echo "Created ${SERVER_DIR}/software_update.zip"
unzip -l "${SERVER_DIR}/software_update.zip"
echo "To regenerate after the binary changes, rerun ./package_update.sh"
