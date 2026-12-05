#!/bin/bash
set -e
cd "$(dirname "$0")"

echo "=== Setting up Berry Plugin Companion ==="
python3 -m venv .venv
.venv/bin/pip install --upgrade pip
.venv/bin/pip install -r requirements.txt

echo ""
echo "Setup complete! Start the companion with:"
echo "  ./run.sh"
