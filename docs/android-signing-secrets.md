# Preparing Android signing secrets from a keystore (JKS)

The Android workflows sign APKs with four repository secrets. This guide explains
how to extract and verify each one from your `*.jks` / `*.keystore` file.

| Secret | Contents |
| --- | --- |
| `ANDROID_KEYSTORE_BASE64` | The entire keystore file, base64-encoded |
| `ANDROID_KEYSTORE_PASSWORD` | The keystore (store) password |
| `ANDROID_KEY_ALIAS` | Exact alias of the signing key entry |
| `ANDROID_KEY_PASSWORD` | The key entry password (usually the same as the store password) |

## 0. Locate your keystore

Use the `*.jks` / `*.keystore` file that was originally used to sign the release APK.
A signing key **cannot** be extracted from an APK — only its public certificate is
stored there. If the keystore or its password is lost, you must create a new one and
uninstall the previously installed app first (signature mismatch prevents updates;
game data in the `SOH` folder on shared storage survives an uninstall).

To check which keystore/alias signed an installed app, pull its APK from the device
and compare certificates:

```bash
adb shell pm path com.linkzenic.soh          # copy the base.apk path from the output
adb pull <path-from-above> app.apk
keytool -printcert -jarfile app.apk          # note the SHA-256
keytool -list -v -keystore your.jks          # compare the SHA-256 of each alias
```

## 1. Verify the keystore opens

`keytool` ships with any JDK. On Windows without a standalone JDK, Android Studio's
bundled runtime works too: `C:\Program Files\Android\Android Studio\jbr\bin\keytool.exe`.

```bash
keytool -list -keystore your.jks
# enter the store password when prompted
```

- Lists entries -> the keystore and password are fine, continue.
- `Integrity check failed... password was incorrect` -> wrong store password.
- ASN.1 / DER / `Tag number over 30` errors -> the file itself is not keystore data
  (this is exactly the Gradle error seen when the base64 secret is corrupt).

## 2. Get the alias

In the `keytool -list` output, every private key line looks like:

```
myalias, Dec 2, 2026, PrivateKeyEntry,
```

Use the alias from the `PrivateKeyEntry` line (not `TrustedCertificateEntry`).
If there are several, pick the one whose SHA-256 matches the installed app (step 0).

## 3. Determine the key password

If you never set a separate key password, it equals the store password — this is the
default for both `keytool -genkeypair` (empty input) and Android Studio. Fill
`ANDROID_KEY_PASSWORD` with the same value. A lost *different* key password cannot be
recovered; such a key entry cannot sign an APK.

## 4. Encode the keystore to base64

Linux / Git Bash / WSL:

```bash
base64 -w 0 your.jks > your.jks.b64
```

macOS:

```bash
base64 -i your.jks -o your.jks.b64
```

Windows PowerShell (produces a single line, no BOM):

```powershell
[Convert]::ToBase64String([IO.File]::ReadAllBytes("your.jks")) | Set-Content -NoNewline your.jks.b64
```

Do **not** use `certutil -encode` (it adds `-----BEGIN CERTIFICATE-----` headers) and
do not copy the base64 through editors/chat apps that wrap or reformat long lines.

## 5. Verify the round trip (simulate what CI does)

```bash
base64 -d your.jks.b64 > check.jks
cmp your.jks check.jks                  # no output = identical
keytool -list -keystore check.jks -storepass YOUR_STORE_PASSWORD   # must list your alias
```

On Windows PowerShell compare hashes instead of `cmp`:

```powershell
Get-FileHash your.jks, check.jks
```

If `cmp` fails or `keytool` reports ASN.1 errors, the base64 got mangled — re-encode.

## 6. Set the secrets

GitHub repository -> Settings -> Secrets and variables -> Actions -> New repository
secret. Names are case-sensitive and must match the table at the top exactly. Paste
the **full** contents of `your.jks.b64` into `ANDROID_KEYSTORE_BASE64`.

## 7. Test in CI

Run the **Android Test APK** workflow (Actions tab -> Android Test APK -> Run
workflow). It uploads a signed APK as an artifact without creating a release. If
signing fails again, the workflow's keystore validation step (if installed) prints
the exact reason within the first minute of the build.

## Helper script

`scripts/prepare-signing-secrets.sh` automates steps 1, 2, 4 and 5:

```bash
./scripts/prepare-signing-secrets.sh your.jks [storePassword] [alias]
```

It prints the detected keystore type, the available aliases, writes the base64 file,
verifies the round trip and summarizes what to paste into which secret. Requires
`keytool` on PATH (run it from WSL or Git Bash on Windows).
