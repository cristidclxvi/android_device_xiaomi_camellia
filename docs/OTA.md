# OTA updates for unofficial camellia builds

The LineageOS updater (`org.lineageos.updater`) can talk to any HTTPS endpoint that returns a
static JSON document. This document describes how it is wired up here, so users on our builds get
update notifications instead of sideloading by hand.

## How the app finds the endpoint

`app/src/main/java/org/lineageos/updater/deviceinfo/DeviceInfoUtils.kt` in
`LineageOS/android_packages_apps_Updater` reads a system property:

```kotlin
private const val PROP_UPDATER_URI = "lineage.updater.uri"
val updaterUri: String get() = SystemProperties.get(PROP_UPDATER_URI, "")
```

If the property is empty the app falls back to the official LineageOS API, which has no entry for
an unofficial device — the result is a permanent "no updates available".

The property is set in `vendor.prop`:

```
lineage.updater.uri=https://cristidclxvi.github.io/android_device_xiaomi_camellia/ota/camellia.json
```

It is baked into `/vendor/build.prop` at build time. It cannot be changed on a running device
without root, so it has to be part of a build — users on older builds only see updates after they
sideload the first build that contains it.

## What the endpoint must return

A JSON array. Shape taken from the updater's own README
(`LineageOS/android_packages_apps_Updater`):

```json
[
  {
    "datetime": 1796083200,
    "files": [
      {
        "filename": "lineage-23.2-20261130-UNOFFICIAL-camellia.zip",
        "os_patch_level": "2026-11-01",
        "os_sdk_level": 36,
        "sha256": "b5de99668a1fe64a4fe5beeb8d3300dac0fc9a1581e149d73b3583f7d375d6d3",
        "size": 1055588129,
        "url": "https://github.com/cristidclxvi/android_device_xiaomi_camellia/releases/download/23.2-20261130/lineage-23.2-20261130-UNOFFICIAL-camellia.zip"
      }
    ],
    "type": "nightly",
    "version": "23.2"
  }
]
```

| Field | Meaning |
|---|---|
| `datetime` | Build date as a UNIX timestamp. The app compares this against the installed build; a lower value is not offered as an update. |
| `files[].filename` | Name the downloaded file gets on the device. |
| `files[].sha256` | Checked after download; a mismatch aborts the update. |
| `files[].size` | In bytes, used for the progress bar and for sanity checks. |
| `files[].url` | Direct HTTPS link to the package. GitHub release assets work, but the release must be published — draft assets return 404. |
| `files[].os_patch_level` | Optional, shown in the update card. |
| `files[].os_sdk_level` | Optional, SDK level of the build (36 for Android 16). |
| `type` | `nightly`, `unofficial`, … shown in the UI. |
| `version` | LineageOS version string, `23.2`. |

Multiple entries can be present; the app picks the newest one it can use.

## Generating the document

`tools/ota-json.py` builds the JSON from a finished ZIP:

```bash
./tools/ota-json.py \
  --zip out/target/product/camellia/lineage-23.2-20261130-UNOFFICIAL-camellia.zip \
  --url https://github.com/cristidclxvi/android_device_xiaomi_camellia/releases/download/23.2-20261130/lineage-23.2-20261130-UNOFFICIAL-camellia.zip \
  --patch-level 2026-11-01 \
  --type nightly \
  > ota/camellia.json
```

It reads size and SHA-256 from the file itself, so the numbers in the document always match the
artifact. Commit the result next to the release.

## Hosting

Any static HTTPS host works. The simplest option is GitHub Pages on this repository:

1. Settings → Pages → Source: *Deploy from a branch*, branch `main`, folder `/` (or `/docs`).
2. The file in this repository is `ota/camellia.json`, reachable at
   `https://cristidclxvi.github.io/android_device_xiaomi_camellia/ota/camellia.json`.
3. After changing the JSON, Pages takes up to a minute to serve the new version.

A plain `curl` against the URL should return the array. HTML error pages, redirects to a login or
a 404 are the usual reasons the app reports "no updates".

## The part that actually breaks: signatures

This is the most common reason a self-built OTA is offered but never installs.

Recovery verifies the package against the keys in `/system/etc/security/otacerts.zip` of the
**installed** build. On this device that file contains `releasekey.x509.pem` of the maintainer:

```
subject = CN=cristidclxvi
SHA-256 = 29:7B:27:12:B2:9B:D3:F8:9D:0A:53:59:56:6A:77:0B:86:61:61:F9:46:76:E0:19:69:FB:70:0D:45:76:1C:5D
```

A package signed with a different key (for example the public AOSP test key, `CN=Android`) is
rejected. Two consequences:

- Every build published through this endpoint must be signed with the **same** key as the build
  currently installed. Keep the signing keys stable across releases.
- Switching keys requires one clean flash and wipes `/data`. Announce it, do not ship it silently.

Check what a package is signed with before uploading:

```bash
unzip -p lineage-*.zip META-INF/CERT.RSA > /tmp/cert.rsa
openssl pkcs7 -inform DER -in /tmp/cert.rsa -print_certs -out /tmp/cert.pem
openssl x509 -in /tmp/cert.pem -noout -subject -fingerprint -sha256
```

## Non-A/B devices

`camellia` has no A/B slots. The updater therefore cannot flip slots; it hands the package to
recovery (`/cache/recovery/command`) and reboots into it. Requirements:

- The ZIP must be a full OTA produced by `ota_from_target_files` (the normal `mka bacon` output),
  not a raw image.
- Recovery must be able to verify it — see the signing section above.
- The update takes minutes during which the device is unusable; warn users in the update card by
  keeping `type` honest (`nightly` for scheduled, `experimental`/`unofficial` otherwise).

If the in-app path fails on a specific recovery build, sideloading the identical ZIP from the same
release always works — document that fallback instead of removing the endpoint.

## Verifying on a device

```bash
adb shell getprop lineage.updater.uri          # must print your URL
adb logcat -s UpdaterService UpdateCheck       # watch the request and the JSON parse
```

Open Settings → System → Updater. The expected states:

| Result | Meaning |
|---|---|
| "No updates available" | endpoint reachable, `datetime` not newer than installed |
| Update listed with size and date | endpoint correct — installation is the next test |
| "Unable to check for updates" | URL wrong, 404, TLS problem, or invalid JSON |

## Checklist before publishing a release

1. ZIP built with the same signing key as the currently installed build
2. `sha256` and `size` in the JSON taken from the actual file (`tools/ota-json.py` does this)
3. Release asset published (not a draft) — draft URLs return 404
4. `datetime` newer than the installed build
5. `curl` on the endpoint returns the array
6. One test device updated successfully, or the fallback documented
