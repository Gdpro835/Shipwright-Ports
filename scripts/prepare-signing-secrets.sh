#!/usr/bin/env bash
# Prepares the four GitHub Actions secrets for Android APK signing from a .jks/.keystore file.
# Usage: ./scripts/prepare-signing-secrets.sh path/to/keystore.jks [storePassword] [alias]
#
# Verifies the keystore, lists available aliases, writes the base64 file, checks the
# base64 round trip and prints what to paste into which repository secret.
set -euo pipefail

KS="${1:?Usage: $0 path/to/keystore.jks [storePassword] [alias]}"
[ -f "$KS" ] || {
    echo "error: '$KS' not found"
    exit 1
}

command -v keytool >/dev/null 2>&1 || {
    echo "error: keytool not found on PATH (install a JDK, or use Android Studio's bundled JBR,"
    echo "       or run this script from WSL / Git Bash)"
    exit 1
}

STORE_PASS="${2:-}"
ALIAS="${3:-}"

# Same magic-byte check the CI validation step uses.
MAGIC=$(od -An -tx1 -N2 "$KS" | tr -d ' \n')
case "$MAGIC" in
    feed) TYPE=JKS ;;
    3082 | 3083 | 3084) TYPE=PKCS12 ;;
    *) echo "error: '$KS' is not keystore data (starts with 0x$MAGIC)"; exit 1 ;;
esac
echo "keystore: $KS ($TYPE, $(wc -c < "$KS") bytes)"

if [ -z "$STORE_PASS" ]; then
    echo "enter the keystore password:"
    read -rs STORE_PASS
    echo
fi

LIST=$(keytool -list -keystore "$KS" -storepass "$STORE_PASS" 2>&1) || {
    echo "error: keytool cannot open the keystore. keytool said:"
    echo "$LIST" | sed -n '1,4p'
    exit 1
}

ALIASES=$(echo "$LIST" | awk -F', ' '/PrivateKeyEntry/ {print $1}')
echo "private key entries:"
echo "$ALIASES" | sed 's/^/  - /'

if [ -z "$ALIAS" ]; then
    COUNT=$(echo "$ALIASES" | grep -c . || true)
    if [ "$COUNT" -eq 1 ]; then
        ALIAS=$(echo "$ALIASES" | head -1)
        echo "using alias: $ALIAS"
    else
        echo "error: several aliases found, pass one as the 3rd argument: $0 $KS '$STORE_PASS' <alias>"
        exit 1
    fi
fi

if ! echo "$ALIASES" | grep -Fxq "$ALIAS"; then
    echo "error: alias '$ALIAS' not found among the private key entries above"
    exit 1
fi

OUT_B64="${KS%.jks}"
OUT_B64="${OUT_B64%.keystore}"
OUT_B64="${OUT_B64}.b64"
# GNU base64 wraps by default (-w 0 disables it); macOS base64 accepts -i/-o instead.
base64 -w 0 "$KS" > "$OUT_B64" 2>/dev/null || base64 -i "$KS" -o "$OUT_B64"

TMP=$(mktemp)
base64 -d "$OUT_B64" > "$TMP" 2>/dev/null || base64 -D -i "$OUT_B64" -o "$TMP"
if cmp -s "$KS" "$TMP"; then
    echo "round-trip OK: $OUT_B64 ($(wc -c < "$OUT_B64") base64 chars)"
else
    echo "error: base64 round-trip FAILED, do not use $OUT_B64"
    rm -f "$TMP"
    exit 1
fi
rm -f "$TMP"

cat <<EOF

Set these in GitHub -> Settings -> Secrets and variables -> Actions:

  ANDROID_KEYSTORE_BASE64   paste the FULL contents of $OUT_B64
  ANDROID_KEYSTORE_PASSWORD (the keystore password you entered above)
  ANDROID_KEY_ALIAS         $ALIAS
  ANDROID_KEY_PASSWORD      usually the same as the keystore password

Then run the "Android Test APK" workflow to verify signing before a release.
EOF
