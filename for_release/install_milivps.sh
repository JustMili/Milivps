#!/usr/bin/env bash
set -euo pipefail

if [ "$(id -u)" -ne 0 ]; then
    echo "you need root dumbass" >&2
    exit 1
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SERVICE_USER="milivps"
SERVICE_GROUP="milivps"
BIN_PATH="/usr/local/bin/milivps"
WRAPPER_PATH="/usr/local/bin/milivps-daemon"
DATA_DIR="/var/lib/milivps"
LOG_DIR="/var/log/milivps"
LOG_FILE="$LOG_DIR/milivps.log"
UNIT_PATH="/etc/systemd/system/milivps.service"
LOGROTATE_PATH="/etc/logrotate.d/milivps"
PID_FILE="/run/milivps/milivps.pid"

SRC_BIN=""
if [ -f "$SCRIPT_DIR/build/milivps" ]; then
    SRC_BIN="$SCRIPT_DIR/build/milivps"
elif [ -f "$SCRIPT_DIR/milivps" ]; then
    SRC_BIN="$SCRIPT_DIR/milivps"
else
    echo "Error: could not find milivps binary in $SCRIPT_DIR/build/milivps or $SCRIPT_DIR/milivps" >&2
    exit 1
fi

if [ ! -f "$SCRIPT_DIR/config.txt" ] && [ ! -f "$DATA_DIR/config.txt" ]; then
    echo "Error: put config.txt next to this script ($SCRIPT_DIR/config.txt) and run it again." >&2
    exit 1
fi

for cmd in groupadd useradd pkill pgrep; do
    if ! command -v "$cmd" >/dev/null 2>&1; then
        echo "Error: required command '$cmd' is missing." >&2
        exit 1
    fi
done

USE_SYSTEMD=0
if command -v systemctl >/dev/null 2>&1 && [ -d /run/systemd/system ]; then
    USE_SYSTEMD=1
elif ! command -v runuser >/dev/null 2>&1 && ! command -v su >/dev/null 2>&1; then
    echo "Error: neither systemd nor runuser/su is available to start milivps." >&2
    exit 1
fi

if ! getent group "$SERVICE_GROUP" >/dev/null 2>&1; then
    groupadd --system "$SERVICE_GROUP"
fi

if ! id -u "$SERVICE_USER" >/dev/null 2>&1; then
    NOLOGIN_SHELL="/usr/sbin/nologin"
    if [ ! -x "$NOLOGIN_SHELL" ]; then
        NOLOGIN_SHELL="/bin/false"
    fi
    useradd --system --gid "$SERVICE_GROUP" --home-dir "$DATA_DIR" --no-create-home --shell "$NOLOGIN_SHELL" "$SERVICE_USER"
fi

if [ "$USE_SYSTEMD" -eq 1 ]; then
    systemctl stop milivps.service 2>/dev/null || true
fi
pkill -TERM -u "$SERVICE_USER" 2>/dev/null || true
for _ in 1 2 3 4 5 6 7 8 9 10; do
    pgrep -u "$SERVICE_USER" >/dev/null 2>&1 || break
    sleep 1
done
pkill -KILL -u "$SERVICE_USER" 2>/dev/null || true

install -m 0755 -o root -g root "$SRC_BIN" "$BIN_PATH"

install -d -m 0700 -o "$SERVICE_USER" -g "$SERVICE_GROUP" "$DATA_DIR"
if [ -f "$SCRIPT_DIR/config.txt" ] && [ ! -f "$DATA_DIR/config.txt" ]; then
    install -m 0600 "$SCRIPT_DIR/config.txt" "$DATA_DIR/config.txt"
elif [ -f "$SCRIPT_DIR/config.txt" ]; then
    echo "Keeping existing $DATA_DIR/config.txt (the one next to the script was NOT copied)."
fi
chown -R "$SERVICE_USER:$SERVICE_GROUP" "$DATA_DIR"
if command -v setfacl >/dev/null 2>&1; then
    setfacl -b "$DATA_DIR" 2>/dev/null || true
fi

LOG_GROUP="$SERVICE_GROUP"
if getent group adm >/dev/null 2>&1; then
    LOG_GROUP="adm"
fi
install -d -m 0750 -o "$SERVICE_USER" -g "$LOG_GROUP" "$LOG_DIR"
touch "$LOG_FILE"
chown "$SERVICE_USER:$SERVICE_GROUP" "$LOG_FILE"
chmod 0600 "$LOG_FILE"

rm -f "$LOGROTATE_PATH"

cat <<'EOF' > "$WRAPPER_PATH"
#!/usr/bin/env bash
set -euo pipefail

BIN_PATH="/usr/local/bin/milivps"
DATA_DIR="/var/lib/milivps"
LOG_FILE="/var/log/milivps/milivps.log"
MAX_BYTES=$((10 * 1024 * 1024))
KEEP_FILES=3
CHILD_PID=""
SLEEP_PID=""

rotate_if_needed() {
    local size i
    size=$(stat -c%s "$LOG_FILE" 2>/dev/null || echo 0)
    if [ "$size" -lt "$MAX_BYTES" ]; then
        return 0
    fi
    i=$((KEEP_FILES - 1))
    while [ "$i" -ge 1 ]; do
        if [ -f "${LOG_FILE}.$i" ]; then
            mv -f "${LOG_FILE}.$i" "${LOG_FILE}.$((i + 1))" || true
        fi
        i=$((i - 1))
    done
    cp -f "$LOG_FILE" "${LOG_FILE}.1" || true
    : > "$LOG_FILE"
}

stop() {
    if [ -n "$SLEEP_PID" ]; then
        kill "$SLEEP_PID" 2>/dev/null || true
    fi
    if [ -n "$CHILD_PID" ]; then
        kill -TERM "$CHILD_PID" 2>/dev/null || true
        wait "$CHILD_PID" 2>/dev/null || true
    fi
    exit 0
}

trap stop INT TERM
umask 0077
cd "$DATA_DIR"

while true; do
    rotate_if_needed
    "$BIN_PATH" >> "$LOG_FILE" 2>&1 &
    CHILD_PID=$!
    while kill -0 "$CHILD_PID" 2>/dev/null; do
        sleep 30 >/dev/null 2>&1 &
        SLEEP_PID=$!
        wait -n "$CHILD_PID" "$SLEEP_PID" || true
        kill "$SLEEP_PID" 2>/dev/null || true
        rotate_if_needed
    done
    sleep 2
done
EOF
chmod 0755 "$WRAPPER_PATH"

if [ "$USE_SYSTEMD" -eq 1 ]; then
    cat <<'EOF' > "$UNIT_PATH"
[Unit]
Description=MiliVPS Homelab Service
After=network-online.target
Wants=network-online.target

[Service]
Type=simple
User=milivps
Group=milivps
WorkingDirectory=/var/lib/milivps
ExecStart=/usr/local/bin/milivps-daemon
Restart=always
RestartSec=3
UMask=0077

NoNewPrivileges=true
PrivateTmp=true
ProtectSystem=strict
ProtectHome=true
ReadWritePaths=/var/lib/milivps /var/log/milivps
LockPersonality=true
RestrictSUIDSGID=true
CapabilityBoundingSet=
AmbientCapabilities=

StandardOutput=null
StandardError=null

[Install]
WantedBy=multi-user.target
EOF
    chmod 0644 "$UNIT_PATH"
    systemctl daemon-reload
    systemctl enable milivps.service
    systemctl restart milivps.service
else
    install -d -m 0755 -o root -g root /run/milivps
    if command -v runuser >/dev/null 2>&1; then
        nohup runuser -u "$SERVICE_USER" -- "$WRAPPER_PATH" >/dev/null 2>&1 &
    else
        nohup su -s /bin/sh "$SERVICE_USER" -c "$WRAPPER_PATH" >/dev/null 2>&1 &
    fi
    echo $! > "$PID_FILE"
fi

sleep 3
if pgrep -u "$SERVICE_USER" -x milivps >/dev/null 2>&1; then
    echo "Installed and started milivps."
else
    echo "Installed, but milivps is NOT running. Check $LOG_FILE" >&2
    exit 1
fi

echo "Config:   $DATA_DIR/config.txt"
echo "Log file: $LOG_FILE"