#!/usr/bin/env bash
set -euo pipefail

if [ "$(id -u)" -ne 0 ]; then
    echo "you need root dumbass" >&2
    exit 1
fi

SERVICE_USER="milivps"
SERVICE_GROUP="milivps"
BIN_PATH="/usr/local/bin/milivps"
WRAPPER_PATH="/usr/local/bin/milivps-daemon"
DATA_DIR="/var/lib/milivps"
LOG_DIR="/var/log/milivps"
UNIT_PATH="/etc/systemd/system/milivps.service"
LOGROTATE_PATH="/etc/logrotate.d/milivps"
RUN_DIR="/run/milivps"

if command -v systemctl >/dev/null 2>&1 && [ -d /run/systemd/system ]; then
    systemctl stop milivps.service 2>/dev/null || true
    systemctl disable milivps.service 2>/dev/null || true
    rm -f "$UNIT_PATH"
    systemctl daemon-reload
fi

if id -u "$SERVICE_USER" >/dev/null 2>&1; then
    pkill -TERM -u "$SERVICE_USER" 2>/dev/null || true
    for _ in 1 2 3 4 5 6 7 8 9 10; do
        pgrep -u "$SERVICE_USER" >/dev/null 2>&1 || break
        sleep 1
    done
    pkill -KILL -u "$SERVICE_USER" 2>/dev/null || true
    sleep 1
fi

rm -f "$BIN_PATH" "$WRAPPER_PATH" "$LOGROTATE_PATH"
rm -rf "$RUN_DIR"

REPLY=""
read -r -p "Remove data and config ($DATA_DIR) and logs ($LOG_DIR)? [y/N] " REPLY || true
if [[ "$REPLY" =~ ^[Yy]$ ]]; then
    rm -rf "$DATA_DIR" "$LOG_DIR"
fi

if id -u "$SERVICE_USER" >/dev/null 2>&1; then
    userdel "$SERVICE_USER" || { echo "Error: could not delete user $SERVICE_USER" >&2; exit 1; }
fi
if getent group "$SERVICE_GROUP" >/dev/null 2>&1; then
    groupdel "$SERVICE_GROUP" || { echo "Error: could not delete group $SERVICE_GROUP" >&2; exit 1; }
fi

echo "Uninstalled milivps (I hope) :)"