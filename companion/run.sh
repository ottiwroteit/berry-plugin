#!/bin/bash
set -e
cd "$(dirname "$0")"

if [ ! -d ".venv" ]; then
  ./setup.sh
fi

echo "Starting Berry Plugin Companion on http://127.0.0.1:8788 ..."
exec .venv/bin/python server.py
