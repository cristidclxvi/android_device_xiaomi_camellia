#!/usr/bin/env python3
"""Build the OTA JSON entry for the camellia Updater from a finished zip.

Usage:
    python3 ota-json.py lineage-24.0-20261223-UNOFFICIAL-camellia.zip \
        "https://github.com/cristidclxvi/android_device_xiaomi_camellia/releases/download/24.0-20261223/lineage-24.0-20261223-UNOFFICIAL-camellia.zip" > ota/camellia.json

Everything is taken from the zip itself (size, sha256) and its
META-INF/com/android/metadata (timestamp, patch level, sdk level,
ota-property-files).
"""
import hashlib, json, os, sys, zipfile


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def metadata(path):
    with zipfile.ZipFile(path) as z:
        raw = z.read("META-INF/com/android/metadata").decode("utf-8", "replace")
    out = {}
    for line in raw.splitlines():
        if "=" in line:
            k, v = line.split("=", 1)
            out[k.strip()] = v.strip()
    return out


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    zip_path, url = sys.argv[1], sys.argv[2]
    md = metadata(zip_path)
    entry = {
        "datetime": int(md["post-timestamp"]),
        "files": [{
            "filename": os.path.basename(zip_path),
            "os_patch_level": md.get("post-security-patch-level", ""),
            "os_sdk_level": int(md.get("post-sdk-level") or 0),
            "ota_property_files": md.get("ota-property-files", ""),
            "sha256": sha256(zip_path),
            "size": os.path.getsize(zip_path),
            "url": url,
        }],
        "type": "UNOFFICIAL",
        "version": "24.0",
    }
    json.dump([entry], sys.stdout, indent=2)
    print()


if __name__ == "__main__":
    main()
