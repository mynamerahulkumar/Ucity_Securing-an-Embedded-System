#!/bin/bash
set -euo pipefail

term_handler() {
  echo "Received termination signal. Exiting..."
  exit 0
}

trap 'term_handler' INT TERM

umask 077
/app/generate_hashed_users
chmod 600 /app/hashed_users.txt /app/users.txt

while true; do
  /app/login || true
done
