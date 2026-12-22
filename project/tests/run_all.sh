#!/bin/bash
set -euo pipefail

DIR="$(cd "$(dirname "$0")" && pwd)"
chmod +x "$DIR"/*.sh

"$DIR/test_password_security.sh"
"$DIR/test_buffer_overflow.sh"
"$DIR/test_login_lockout.sh"
"$DIR/test_service_hardening.sh"
"$DIR/test_tls.sh"
"$DIR/test_software_update.sh"

echo "All automated tests passed."
