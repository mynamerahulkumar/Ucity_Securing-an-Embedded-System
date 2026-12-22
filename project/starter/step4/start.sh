#!/bin/bash
set -euo pipefail

term_handler() {
  echo "Received termination signal. Exiting..."
  exit 0
}

trap 'term_handler' INT TERM

umask 077

# Generate hashes only when the credential store is missing so lockout state
# survives application restarts.
if [ ! -f /app/hashed_users.txt ]; then
  /app/generate_hashed_users
fi
chmod 600 /app/hashed_users.txt /app/users.txt

while true; do
  /app/login || true
done
