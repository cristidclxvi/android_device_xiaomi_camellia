# Xiaomi Redmi Note 10 5G (camellia)

Device configuration for the Xiaomi Redmi Note 10 5G. The Redmi Note 10T 5G and
the POCO M3 Pro 5G are the same hardware under different names and are covered
by this tree.

```
#
# Copyright (C) 2026 The crDroid, LineageOS Project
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

## Unofficial crDroid 12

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

## Related

- Kernel: [android_kernel_xiaomi_camellia](https://github.com/cristidclxvi/android_kernel_xiaomi_camellia) — 4.14.357-openela, branch `lineage-23.2`
- Connectivity modules: [android_kernel_modules_xiaomi_camellia](https://github.com/cristidclxvi/android_kernel_modules_xiaomi_camellia), branch `lineage-23.2`

The kernel branch started from MiCode's `camellian-t-oss` drop and has since
been merged up to the OpenELA 4.14.357 stable tag, so the MediaTek and Xiaomi
history is intact alongside upstream's. To see what was changed for this
device on top of the merge:

```
git log --oneline v4.14.357-openela..lineage-23.2
```

The Wi-Fi, Bluetooth, GPS, FM and WMT/FEM modules are built from the sources in
the modules repository rather than shipped as prebuilt binaries. `lsmod` on a
running device lists exactly what that produces.

## Credits

This tree targets LineageOS 23.2 and was built against the stock MIUI 14 vendor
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
- [kasowskipawel-hub](https://github.com/kasowskipawel-hub) reviewed both of
  fieldmar's pull requests on a POCO M3 Pro 5G.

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
