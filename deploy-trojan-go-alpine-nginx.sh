#!/bin/sh
# Trojan-Go + Nginx WebSocket deployment for an Alpine-based Nginx container.
# Intended for a container where:
#   - Nginx listens on :80
#   - an external platform terminates HTTPS and forwards HTTP to this container
#   - the container runs as root
#
# This script does NOT configure the external HTTPS/CDN/platform layer.
# Trojan-Go v0.10.6 is the upstream project's old release; review this risk
# before using it for a security-sensitive or long-lived production service.

set -eu

TROJAN_VERSION="v0.10.6"
TROJAN_DIR="/opt/trojan"
LOG_DIR="/var/log/trojan"
CONFIG_FILE="${TROJAN_DIR}/config.json"
BIN_FILE="${TROJAN_DIR}/trojan-go"
PID_FILE="${TROJAN_DIR}/trojan.pid"
START_SCRIPT="${TROJAN_DIR}/start.sh"
STOP_SCRIPT="${TROJAN_DIR}/stop.sh"
INFO_FILE="${TROJAN_DIR}/connection-info.txt"
NGINX_CONF="/etc/nginx/conf.d/default.conf"
ENTRYPOINT_HOOK_DIR="/docker-entrypoint.d"
ENTRYPOINT_HOOK="${ENTRYPOINT_HOOK_DIR}/99-trojan-go.sh"
WS_PORT="10000"

fail() {
    echo "ERROR: $*" >&2
    exit 1
}

[ "$(id -u)" = "0" ] || fail "Run this script as root."
[ -f /etc/alpine-release ] || fail "This script is designed for Alpine Linux containers."
[ -x "$(command -v nginx 2>/dev/null || true)" ] || fail "nginx was not found."
[ -f /etc/nginx/nginx.conf ] || fail "/etc/nginx/nginx.conf was not found."
[ -d /etc/nginx/conf.d ] || fail "/etc/nginx/conf.d was not found."

ARCH="$(uname -m)"
case "$ARCH" in
    x86_64|amd64) RELEASE_ARCH="amd64" ;;
    aarch64|arm64) RELEASE_ARCH="arm64" ;;
    *) fail "Unsupported CPU architecture: $ARCH (supported: x86_64, aarch64)." ;;
esac

PUBLIC_DOMAIN="${PUBLIC_DOMAIN:-}"
if [ -z "$PUBLIC_DOMAIN" ]; then
    printf "Enter the public HTTPS domain (without https://): "
    IFS= read -r PUBLIC_DOMAIN
fi
[ -n "$PUBLIC_DOMAIN" ] || fail "A public domain is required."
case "$PUBLIC_DOMAIN" in
    *://*|*/*|*' '*)
        fail "Enter only the hostname, e.g. proxy.example.com (no scheme, path, or spaces)." ;;
esac

if netstat -lnt 2>/dev/null | grep -q ":${WS_PORT}[[:space:]]"; then
    fail "Port ${WS_PORT} is already listening. Stop the existing Trojan-Go instance or choose another port."
fi

mkdir -p "$TROJAN_DIR" "$LOG_DIR"

echo "[1/7] Installing required Alpine packages..."
apk add --no-cache ca-certificates wget unzip openssl >/dev/null
update-ca-certificates >/dev/null 2>&1 || true

echo "[2/7] Downloading Trojan-Go ${TROJAN_VERSION} (${RELEASE_ARCH})..."
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

ZIP_URL="https://github.com/p4gefau1t/trojan-go/releases/download/${TROJAN_VERSION}/trojan-go-linux-${RELEASE_ARCH}.zip"
wget -q -O "${TMP_DIR}/trojan-go.zip" "$ZIP_URL" ||
    fail "Download failed: $ZIP_URL"

unzip -oq "${TMP_DIR}/trojan-go.zip" -d "$TMP_DIR"
[ -f "${TMP_DIR}/trojan-go" ] || fail "The downloaded archive does not contain trojan-go."
install -m 0755 "${TMP_DIR}/trojan-go" "$BIN_FILE"

echo "[3/7] Generating a new password and random WebSocket path..."
TROJAN_PASSWORD="$(openssl rand -hex 24)"
WS_PATH="/$(openssl rand -hex 16)"

# Back up the current Nginx default site before replacing it.
if [ -f "$NGINX_CONF" ]; then
    BACKUP="${NGINX_CONF}.bak.$(date +%Y%m%d%H%M%S)"
    cp -p "$NGINX_CONF" "$BACKUP"
    echo "      Existing Nginx config backed up to: $BACKUP"
fi

echo "[4/7] Writing Trojan-Go configuration..."
cat > "$CONFIG_FILE" <<EOF
{
  "run_type": "server",
  "local_addr": "127.0.0.1",
  "local_port": ${WS_PORT},
  "remote_addr": "127.0.0.1",
  "remote_port": 80,
  "password": [
    "${TROJAN_PASSWORD}"
  ],
  "log_level": 1,
  "ssl": {
    "verify": false,
    "verify_hostname": false,
    "cert": "",
    "key": "",
    "sni": "",
    "alpn": [
      "http/1.1"
    ]
  },
  "websocket": {
    "enabled": true,
    "path": "${WS_PATH}",
    "host": ""
  },
  "transport_plugin": {
    "enabled": true,
    "type": "plaintext",
    "command": "",
    "option": "",
    "arg": [],
    "env": []
  }
}
EOF
chmod 600 "$CONFIG_FILE"

echo "[5/7] Configuring Nginx WebSocket reverse proxy..."
cat > "$NGINX_CONF" <<EOF
server {
    listen 80;
    listen [::]:80;

    server_name localhost;

    location / {
        root /usr/share/nginx/html;
        index index.html index.htm;
    }

    location ${WS_PATH} {
        proxy_pass http://127.0.0.1:${WS_PORT};
        proxy_http_version 1.1;
        proxy_set_header Upgrade \$http_upgrade;
        proxy_set_header Connection "upgrade";
        proxy_set_header Host \$http_host;
        proxy_read_timeout 3600s;
        proxy_send_timeout 3600s;
        proxy_buffering off;
    }
}
EOF

nginx -t || fail "Nginx configuration test failed. Review ${NGINX_CONF} and its backup."
nginx -s reload || fail "Nginx reload failed."

echo "[6/7] Creating start/stop helpers..."
cat > "$START_SCRIPT" <<'EOF'
#!/bin/sh
set -eu
BIN="/opt/trojan/trojan-go"
CONF="/opt/trojan/config.json"
PID="/opt/trojan/trojan.pid"
LOG="/var/log/trojan/trojan.log"

mkdir -p /var/log/trojan
if [ -f "$PID" ]; then
    oldpid="$(cat "$PID" 2>/dev/null || true)"
    if [ -n "$oldpid" ] && kill -0 "$oldpid" 2>/dev/null; then
        echo "Trojan-Go is already running (PID $oldpid)."
        exit 0
    fi
    rm -f "$PID"
fi

nohup "$BIN" -config "$CONF" >> "$LOG" 2>&1 </dev/null &
newpid=$!
echo "$newpid" > "$PID"
sleep 2

if ! kill -0 "$newpid" 2>/dev/null; then
    rm -f "$PID"
    echo "Trojan-Go failed to start. Check $LOG" >&2
    tail -n 60 "$LOG" 2>/dev/null || true
    exit 1
fi

if command -v netstat >/dev/null 2>&1; then
    if ! netstat -lnt 2>/dev/null | grep -q ':10000[[:space:]]'; then
        echo "Warning: process is running but port 10000 is not yet shown as listening."
        echo "Check $LOG"
    fi
fi
echo "Trojan-Go started (PID $newpid)."
EOF
chmod 0755 "$START_SCRIPT"

cat > "$STOP_SCRIPT" <<'EOF'
#!/bin/sh
set -eu
PID="/opt/trojan/trojan.pid"
if [ ! -f "$PID" ]; then
    echo "PID file not found; Trojan-Go may not be running."
    exit 0
fi
pid="$(cat "$PID" 2>/dev/null || true)"
if [ -n "$pid" ] && kill -0 "$pid" 2>/dev/null; then
    kill "$pid"
    i=0
    while kill -0 "$pid" 2>/dev/null && [ "$i" -lt 10 ]; do
        sleep 1
        i=$((i + 1))
    done
    if kill -0 "$pid" 2>/dev/null; then
        kill -9 "$pid" 2>/dev/null || true
    fi
    echo "Trojan-Go stopped."
else
    echo "Trojan-Go process is not running."
fi
rm -f "$PID"
EOF
chmod 0755 "$STOP_SCRIPT"

echo "[7/7] Starting Trojan-Go in the background..."
"$START_SCRIPT" || fail "Trojan-Go did not start successfully. Check ${LOG_DIR}/trojan.log."

# Install an official nginx-container startup hook if the standard entrypoint
# hook directory is present. This is conditional because some managed
# platforms bypass the official nginx entrypoint.
AUTO_START="not configured"
if [ -d "$ENTRYPOINT_HOOK_DIR" ] && [ -f /docker-entrypoint.sh ]; then
    cat > "$ENTRYPOINT_HOOK" <<'EOF'
#!/bin/sh
# Start Trojan-Go when the official Nginx Docker entrypoint processes hooks.
[ -x /opt/trojan/start.sh ] && /opt/trojan/start.sh
EOF
    chmod 0755 "$ENTRYPOINT_HOOK"
    AUTO_START="installed via ${ENTRYPOINT_HOOK}"
fi

cat > "$INFO_FILE" <<EOF
Trojan server connection information
Address: ${PUBLIC_DOMAIN}
Port: 443
Password: ${TROJAN_PASSWORD}
TLS: enabled
SNI: ${PUBLIC_DOMAIN}
ALPN: http/1.1
Transport: WebSocket
WebSocket Path: ${WS_PATH}
WebSocket Host: ${PUBLIC_DOMAIN}
EOF
chmod 600 "$INFO_FILE"

echo
echo "============================================================"
echo "Trojan-Go deployment finished"
echo "============================================================"
echo "Trojan-Go version : $("$BIN_FILE" -version 2>&1 | sed -n '1p')"
echo "Listen address    : 127.0.0.1:${WS_PORT}"
echo "Public domain     : ${PUBLIC_DOMAIN}"
echo "Public port       : 443 (provided by the external HTTPS platform)"
echo "Password          : ${TROJAN_PASSWORD}"
echo "WebSocket path    : ${WS_PATH}"
echo "TLS               : enabled at the external HTTPS platform"
echo "SNI               : ${PUBLIC_DOMAIN}"
echo "Client ALPN       : http/1.1"
echo "WebSocket Host    : ${PUBLIC_DOMAIN}"
echo "Config file       : ${CONFIG_FILE}"
echo "Log file          : ${LOG_DIR}/trojan.log"
echo "Connection info   : ${INFO_FILE}"
echo "Auto-start        : ${AUTO_START}"
echo
echo "IMPORTANT:"
echo "1. The external platform must forward HTTPS for ${PUBLIC_DOMAIN} to this"
echo "   container's HTTP port 80 and preserve WebSocket Upgrade headers."
echo "   Use HTTP/1.1 for the client ALPN."
echo "3. This script replaces ${NGINX_CONF}; a timestamped backup was created."
echo "4. If Auto-start says 'not configured', container restart will NOT automatically"
echo "   start Trojan-Go. The platform's startup command/entrypoint must be configured."
echo "5. Trojan-Go ${TROJAN_VERSION} is an old upstream release; assess maintenance"
echo "   and security risk before production use."
echo "============================================================"
