#!/usr/bin/env python3
"""Build the OTA JSON document consumed by org.lineageos.updater.

The updater reads the endpoint from the system property `lineage.updater.uri`
and expects a JSON array. Size and SHA-256 are taken from the ZIP itself so the
document can never disagree with the published artifact.

Example:
    ./tools/ota-json.py \
        --zip out/target/product/camellia/lineage-23.2-20261130-UNOFFICIAL-camellia.zip \
        --url https://example.org/lineage-23.2-20261130-UNOFFICIAL-camellia.zip \
        --patch-level 2026-11-01 > ota/camellia.json
"""

import argparse
import hashlib
import json
import os
import re
import sys


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def build_datetime(path):
    """UNIX timestamp of the build.

    Prefers the date embedded in the filename (lineage-23.2-YYYYMMDD-...),
    because that is when the build was produced; falls back to mtime.
    """
    m = re.search(r"-(\d{8})-", os.path.basename(path))
    if m:
        import datetime
        day = datetime.datetime.strptime(m.group(1), "%Y%m%d")
        return int(day.replace(tzinfo=datetime.timezone.utc).timestamp())
    return int(os.path.getmtime(path))


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--zip", required=True, help="finished OTA package")
    ap.add_argument("--url", required=True, help="direct HTTPS link to that package")
    ap.add_argument("--patch-level", default="", help="android security patch level, e.g. 2026-11-01")
    ap.add_argument("--sdk-level", type=int, default=36, help="SDK level of the build (default 36)")
    ap.add_argument("--type", default="nightly", help="build type shown in the UI")
    ap.add_argument("--version", default="23.2", help="LineageOS version string")
    args = ap.parse_args()

    if not os.path.isfile(args.zip):
        sys.exit(f"not found: {args.zip}")

    entry = {
        "datetime": build_datetime(args.zip),
        "files": [
            {
                "filename": os.path.basename(args.zip),
                "sha256": sha256(args.zip),
                "size": os.path.getsize(args.zip),
                "url": args.url,
            }
        ],
        "type": args.type,
        "version": args.version,
    }
    if args.patch_level:
        entry["files"][0]["os_patch_level"] = args.patch_level
    if args.sdk_level:
        entry["files"][0]["os_sdk_level"] = args.sdk_level

    json.dump([entry], sys.stdout, indent=2)
    sys.stdout.write("\n")


if __name__ == "__main__":
    main()
