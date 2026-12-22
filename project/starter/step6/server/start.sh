#!/bin/bash
set -euo pipefail

term_handler() {
  echo "Received termination signal. Exiting..."
  exit 0
}

trap 'term_handler' INT TERM

if [[ ! -f /app/software_update.zip ]]; then
  echo "Missing software_update.zip" >&2
  exit 1
fi

while true; do
  /app/server
done
