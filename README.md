# Xiaomi Redmi Note 10 5G (camellia)

Device configuration for the Xiaomi Redmi Note 10 5G. The Redmi Note 10T 5G and
the POCO M3 Pro 5G are the same hardware under different names and are covered
by this tree.

```
#
# Copyright (C) 2026 The LineageOS Project
#
# SPDX-License-Identifier: Apache-2.0
#
```

## Specifications

| | |
|---|---|
| SoC | MediaTek MT6833 Dimensity 700 |
| CPU | 2x2.2 GHz Cortex-A76 + 6x2.0 GHz Cortex-A55 |
| GPU | Mali-G57 MC2 |
| Memory | 4/6/8 GB LPDDR4X |
| Storage | 64/128 GB UFS 2.2, microSD |
| Display | 6.5" 1080x2400 IPS LCD, 90 Hz |
| Battery | 5000 mAh |
| Rear camera | 48 MP wide + 2 MP depth + 2 MP macro |
| Front camera | 8 MP |
| Shipped with | Android 11, MIUI 12 |

## Models covered

| Model | Name | SKU |
|---|---|---|
| M2103K19C | Redmi Note 10 5G | `camellia` |
| M2103K19I | Redmi Note 10T 5G | `camellia` |
| M2103K19G | Redmi Note 10 5G | `camellian` |
| M2103K19PI | POCO M3 Pro 5G | `camelliap` |
| M2103K19PG | POCO M3 Pro 5G | `camellianp` |

One build serves all five. Both touchscreen controllers, both fingerprint
readers, both backlight ICs, all five display panels and every camera module
combination are compiled in and selected at boot from the bootloader's hardware
IDs.

## Unofficial LineageOS 24.0

This tree is not part of official LineageOS, and no official build exists for
this device. This branch is Android 17. Android 16 is on the
[`lineage-23.2`](../../tree/lineage-23.2) branch.

- Downloads and checksums: [Releases](../../releases)
- Installing: [docs/INSTALL.md](docs/INSTALL.md)
- Why the tree looks the way it does: [docs/NOTES.md](docs/NOTES.md)

### Status

| | |
|---|---|
| Boot, telephony, 5G, mobile data, SMS | works |
| VoLTE | works |
| Wi-Fi 2.4/5 GHz, Bluetooth, GPS, FM radio | works |
| Cameras, main and front | works |
| Depth and macro sensors | auxiliary, not app-visible, same as stock |
| Audio, sensors, fingerprint, IR blaster | works |
| 90 Hz display, touch, auto-brightness | works |
| LiveDisplay including Outdoor mode | works |
| NFC (`camellian` / `camellianp` only) | works; hardware absent on other SKUs |
| Per-app firewall, Data Saver | works |
| Wi-Fi hotspot including tethered DNS | works |
| 32-bit apps (`armeabi-v7a`) | works |

On 24.0 I tested everything in the table again except FM radio, the IR blaster
and NFC. Users report all three working on the M2103K19G.

Built `userdebug`, but not a debuggable build: `ro.debuggable=0`, `ro.secure=1`,
`ro.build.tags=release-keys`. `boot` and `vbmeta` are signed with a test key, so
**never relock the bootloader while this is installed**.

I test on an M2103K19C only. Users have reported the M2103K19G and the
M2103K19PG working, and the M2103K19I with crDroid built from this tree. The
M2103K19PI is expected to work, but no one has reported on it yet.

## Building

The kernel is not in the LineageOS organisation, so it needs a local manifest.
Save this as `.repo/local_manifests/camellia.xml` in a `lineage-24.0` tree:

```xml
<manifest>
  <project name="cristidclxvi/android_device_xiaomi_camellia"
           path="device/xiaomi/camellia" remote="github" revision="lineage-24.0" />
  <project name="cristidclxvi/android_kernel_xiaomi_camellia"
           path="kernel/xiaomi/camellia" remote="github" revision="lineage-24.0" />
  <project name="cristidclxvi/android_kernel_modules_xiaomi_camellia"
           path="kernel/xiaomi/vendor" remote="github" revision="lineage-24.0" />
  <project name="LineageOS/android_device_mediatek_sepolicy_vndr"
           path="device/mediatek/sepolicy_vndr" remote="github" />
  <project name="LineageOS/android_hardware_mediatek"
           path="hardware/mediatek" remote="github" />
  <project name="LineageOS/android_hardware_xiaomi"
           path="hardware/xiaomi" remote="github" />

  <!-- MediaTek IMS. Provides com.mediatek.ims, which binds the
       IRadio/imsAospSlot1|2 instances the MTK RIL registers. Without it no
       ImsService is bound and calls fall back to GSM instead of using VoLTE.
       Pinned to a SHA on purpose: the payload is a prebuilt APK that gets our
       platform signature, so it must not change under us. The APK was built
       for Android 16. It registers and carries VoLTE calls on 17. -->
  <project name="cristidclxvi/android_vendor_mediatek_ims"
           path="vendor/mediatek/ims" remote="github"
           revision="32a265afc6a297b20e8c8a4c870133de0e188884" />

  <!-- Kernel compiler. LineageOS ships clang r547379 and newer; this 4.14
       tree needs r383902, which AOSP keeps only on its Android 12 branches.
       Nothing else is needed: the kernel builds with LLVM=1 LLVM_IAS=1, so no
       GCC and no GNU binutils. -->
  <project name="platform/prebuilts/clang/host/linux-x86"
           path="prebuilts/clang/host/linux-x86-r383902"
           remote="aosp" revision="refs/tags/android-12.1.0_r27"
           clone-depth="1" />
</manifest>
```

That branch of the toolchain also carries an `Android.mk` which the current
build system refuses to see under `prebuilts/`, and which would pull in test
binaries this tree does not ship. Nothing in it is meant to be built, so mark
the directory once after syncing:

```
touch prebuilts/clang/host/linux-x86-r383902/.find-ignore
```

Apply the patches in [`patches/`](patches). They change repositories the
LineageOS manifest already provides and they are not optional. Then:

```
source build/envsetup.sh
lunch lineage_camellia-cp2a-userdebug
mka bacon
```

Proprietary blobs are not included. Extract them from a device running stock
MIUI 14 V14.0.6.0 with `./extract-files.py`.

A build from these repositories is functionally identical to a release but not
bit-identical. `CONFIG_LTO_CLANG` and `CONFIG_CFI_CLANG` make the kernel
non-deterministic, the build date and version strings are baked into the system
properties, and released images are signed with a private release key that is
not published, so your own build gets whichever keys you sign it with.

## Related

- Kernel: [android_kernel_xiaomi_camellia](https://github.com/cristidclxvi/android_kernel_xiaomi_camellia) — 4.14.357-openela, branch `lineage-24.0`
- Connectivity modules: [android_kernel_modules_xiaomi_camellia](https://github.com/cristidclxvi/android_kernel_modules_xiaomi_camellia), branch `lineage-24.0`

The kernel branch started from MiCode's `camellian-t-oss` drop and has since
been merged up to the OpenELA 4.14.357 stable tag, so the MediaTek and Xiaomi
history is intact alongside upstream's. To see what was changed for this
device on top of the merge:

```
git log --oneline v4.14.357-openela..lineage-24.0
```

The Wi-Fi, Bluetooth, GPS, FM and WMT/FEM modules are built from the sources in
the modules repository rather than shipped as prebuilt binaries. `lsmod` on a
running device lists exactly what that produces.

## Credits

This tree targets LineageOS 24.0 and was built against the stock MIUI 14 vendor
image, but it is not the first camellia work and should not read as though it
were.

Some of it is carried verbatim from the camellia tree at
[dm700-devs/device_xiaomi_camellia](https://github.com/dm700-devs/device_xiaomi_camellia):
the power HAL extension under `power/`, the vendor SELinux policy under
`sepolicy/vendor/`, several of the `rootdir/etc/init.*.rc` files, and the
extract-utils scaffolding. Those files are unmodified, copyright headers
included.

Thanks to the people who wrote them: rio004, bengris32, Zinadin Zidan,
SahilSonar, Matsvei Niaverau, Jerry Zhang, Arne Coucheron and Arian.

Anyone can check exactly what is shared and what is not:

```
git clone https://github.com/dm700-devs/device_xiaomi_camellia /tmp/dm700
diff -rq . /tmp/dm700 --exclude=.git
```

The files under `configs/` are extracted from the stock vendor image. They are
byte-identical in any camellia tree because they all come out of the same MIUI
image, not because one was copied from another.

### Contributions

These came from other people's forks and pull requests. Each was reviewed before
it went in, some with changes the commit messages describe, and the commits keep
their authors.

- [fieldmar](https://github.com/fieldmar): found why VoLTE never registered and
  fixed it; the Redmi Note 13 5G (`gold`) Wi-Fi and Bluetooth firmware; the
  Codec2 patch that stops long video sessions from killing the decoder; the
  Wi-Fi repeater hotspot.
- [Clément Songis](https://github.com/clement-songis): LineageOS charging control
  and the fast charge toggle, charging power reporting, zram writeback and the
  lmkd tuning that goes with it, the A2DP reconnect patch, and NFC verification
  on `camellian`.
- [Sushrut1101](https://github.com/Sushrut1101) for dm700-devs, and crDroid, chose
  and shipped that `gold` firmware set for camellia first.
- [PawelKowalsky](https://github.com/PawelKowalsky) reviewed fieldmar's first two
  pull requests on a POCO M3 Pro 5G, found why Bluetooth headsets were refused,
  and wrote the update feed for the Updater app.
- [Wmakes](https://github.com/Wmakes): the fix for 5 GHz Wi-Fi on channel 100, and
  the MTKClient steps in the install guide.
- [sksalapur](https://github.com/sksalapur): 5G standalone and SIM hotswap.
  [FerFemNemBem](https://github.com/FerFemNemBem) found that fix and had it tested
  on Jio.
- [jioele](https://github.com/jioele): two kernel fixes, for `close_range()` and for
  cgroup pressure triggers.

## License

Apache-2.0, see [LICENSE](LICENSE). Two files under `prebuilt/` are not covered
by it:

- `prebuilt/dtbo.img` is Xiaomi's factory device tree overlay, shipped byte for
  byte because the published kernel sources do not contain what it is built
  from.
- `prebuilt/dtb/camellia.dtb` is GPL-2.0-only, compiled from the kernel device
  tree sources published in the kernel repository above.

Configuration files taken from the stock vendor image — the audio, media,
thermal and regional property files under `configs/` — remain the property of
Xiaomi and MediaTek and are redistributed unmodified.
