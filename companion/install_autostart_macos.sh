#!/bin/bash
set -e
cd "$(dirname "$0")"
COMPANION_DIR="$(pwd)"

if [ ! -d ".venv" ]; then
  ./setup.sh
fi

PLIST_PATH="$HOME/Library/LaunchAgents/com.ottiaudio.berry.companion.plist"
mkdir -p "$HOME/Library/LaunchAgents"

cat > "${PLIST_PATH}" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>Label</key>
    <string>com.ottiaudio.berry.companion</string>
    <key>ProgramArguments</key>
    <array>
        <string>${COMPANION_DIR}/.venv/bin/python</string>
        <string>${COMPANION_DIR}/server.py</string>
    </array>
    <key>WorkingDirectory</key>
    <string>${COMPANION_DIR}</string>
    <key>RunAtLoad</key>
    <true/>
    <key>KeepAlive</key>
    <true/>
    <key>StandardOutPath</key>
    <string>/tmp/berry-companion.log</string>
    <key>StandardErrorPath</key>
    <string>/tmp/berry-companion.err</string>
</dict>
</plist>
EOF

launchctl unload "${PLIST_PATH}" 2>/dev/null || true
launchctl load -w "${PLIST_PATH}"

echo "Berry Companion is now installed as a silent macOS background service!"
echo "It will start automatically every time you log in — no Terminal needed."
