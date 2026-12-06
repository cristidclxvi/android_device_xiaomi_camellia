# Patches to shared LineageOS repositories

These are **not** part of the device tree. They modify repositories the
LineageOS manifest already provides, so a buildbot build from the stock manifest
will not have them. Apply before building.

Kernel changes are not here — they are commits in
[android_kernel_xiaomi_camellia](https://github.com/cristidclxvi/android_kernel_xiaomi_camellia).

| Patch | Repository | Why |
|---|---|---|
| `connectivity_android16_on_kernel414.patch` | `packages/modules/Connectivity` | Android 16 hard-requires kernel 4.19+ in the BPF loader. On 4.14 the loader exits fatally and `reboot_on_failure` turns that into a silent boot loop with no crash record. Also tolerates `ENOTSUPP` (524) from `BPF_MAP_GET_NEXT_KEY`, which 4.14 returns for LPM_TRIE maps because `trie_get_next_key` only landed in 4.20. Bumping the 4.14 sublevel does **not** retire this: the checks test 4.19/4.20/5.4, so no 4.14.x can satisfy them. Verified still required on 4.14.357-openela, where `kernel/bpf/btf.c` is also still absent. |
| `wifi_mtk_configurechip_quirk.patch` | `packages/modules/Wifi` | The Android-13-era MTK vendor HAL configures the chip correctly but reports failure, because Android 16's newer AIDL chip queries return empty on it. `HalDeviceManager` aborted on that. |
| `wifi_countrycode_chip_fallback.patch` | `packages/modules/Wifi` | Wi-Fi is weak at range because the country code never reaches the radio, so gen4m runs the worldwide row of its TX power table. `WifiCountryCode` only ever pushes the country through `ConcreteClientModeManager`, i.e. wpa_supplicant, which delivers it as a vendor `driver_cmd`. We build without `BOARD_WPA_SUPPLICANT_PRIVATE_LIB`, so soong compiles with `-DANDROID_LIB_STUB` and `.driver_cmd` is left out of `wpa_driver_nl80211_ops` entirely — every driver command fails with an empty `ServiceSpecificException`, deterministically, forever. A private lib would not help: the stock `wlan_drv_gen4m.ko` has no `COUNTRY` handler. It does export `mtk_cfg80211_vendor_set_country_code`, reached by the chip-level vendor HAL, which SoftAP start already uses successfully — kernel log shows `Set country code: ID` and the scan then reports `Country Code = ID`. This falls back to that path for client mode. |
| `livedisplay_sysfs_se_value.patch` | `hardware/lineage/interfaces` | Adds a configurable enable value to the sysfs SunlightEnhancement HAL. camellia's panel needs `2` or `3` written to `mtk_fb_hbm`; `1` is the normal operating current and looks like a no-op. |
| `bluetooth_mtk_sniff_subrating.patch` | `packages/modules/Bluetooth` | The connsys controller advertises sniff-subrating support, then answers `HCI_Sniff_Subrating` (0x0811) with a Command Status event carrying `COMMAND_DISALLOWED` instead of the Command Complete the spec requires. AOSP asserts on the response *form* and aborts (`system/gd/hci/hci_layer.cc:278`), so `com.android.bluetooth` crash-loops and any audio link drops. Reproduced with AirPods Pro 3: crash within seconds of pressing play. Affects every sniff-subrating-capable headset, not one vendor. |
| `bluetooth_a2dp_reconnect_after_profile_drop.patch` | `packages/modules/Bluetooth` | A multipoint headset goes silent after handing audio to its other source, while the UI still says "connected". Traced on a Jabra Elite 45h: it sends `AVDTP SUSPEND` when switching to the PC, then `AVDTP ABORT` 5.6 s later and tears down the transport L2CAP channel. The phone is blameless — it stops streaming cleanly at the SUSPEND and sends nothing during those 5.6 s. A2DP therefore goes to `STATE_DISCONNECTED` while **HFP stays connected**, so the ACL never drops and the UI keeps showing the device as connected, but media has no route left. `PhonePolicy.processProfileStateChanged()` only calls `connectOtherProfile()` from its `STATE_CONNECTED` branch — its single call site — so nothing ever re-arms the retry, since no profile transitions again. `processConnectOtherProfiles()` would already do the right thing if it were ever scheduled. This schedules it when an established A2DP or HFP link drops but the device still has at least one profile up. Only those two are retry-bounded in `processConnectOtherProfiles()` (`mA2dpRetrySet`, `mHeadsetRetrySet`); the others are retried unconditionally, so reacting to every profile, or to a failed `CONNECTING` attempt, could loop every 6 s while HFP stays up. Not device-specific and not a driver bug: the vendor HAL and controller firmware are the stock MIUI blobs, and the logic is byte-identical to AOSP `main`. Affects every multipoint headset that aborts rather than merely suspending. |
| `bluetooth_mtk_stray_command_response.patch` | `packages/modules/Bluetooth` | Every few days `com.android.bluetooth` aborts twice in a row and comes back on the third start, dropping whatever is connected. The first abort is the GD HCI layer asserting on a response it was not waiting for: `hci_layer.cc: Waiting for LE_REMOVE_ADVERTISING_SET(0x203c), got LE_SET_EXTENDED_ADVERTISING_ENABLE(0x2039)`, also seen while waiting for `LE_SET_RANDOM_ADDRESS` and `LE_SET_EXTENDED_SCAN_ENABLE`, and once with a stray `LE_SET_EXTENDED_SCAN_ENABLE`. The host sends one command at a time, so the second Command Complete for an LE enable command that was already answered comes from the stock MediaTek HAL or the connsys controller. The second abort is the HAL failing its first re-initialisation (`hci_backend_aidl.cc:40 initializationComplete`). One mostly idle M2103K19C on 20260830 logged 7 such pairs in 21 days. The patch adds one filter at the entry of `on_hci_event()` that drops a Command Complete or Command Status answering no outstanding command, with an error log, as the pre-GD stack did ("command complete event with no matching command"). It runs before the event is logged to metrics against the wrong command (with no command outstanding, that logging dereferences a null command view) and before upstream's asserts, which are left as they are. Flow control (opcode 0x0) and the after-timeout path are untouched. The outstanding command keeps waiting for its own answer and its HCI timeout stays armed, so if the dropped event really was that answer, `on_hci_timeout()` recovers exactly as before. The four upstream death tests that encoded the abort are replaced by five tests for this behaviour (`bluetooth_test_gd_unit`, host): each aborts without the patch, three with the exact production message, and one proves the timeout still fires. To spot it in the field: `adb logcat -d | grep "Discarding unexpected"`. |
| `fmradio_rds_lp64_struct.patch` | `packages/apps/FMRadio` | RDS never appears, on every station, because the FM JNI can never read it. `COM_read_rds_data()` accepts the read only if it returns exactly `sizeof(RDSData_Struct)`, but `struct rds_group_cnt` in `jni/fmr/fm.h` declares its 33 counters `unsigned long` where the kernel's `struct rds_group_cnt_t` uses `unsigned int`. On LP64 that makes the userspace struct 824 bytes against the kernel's 688, so the length check fails every time and `readRds()` reports no events forever. Only the arm64 JNI is installed, so the app always hits it; on a 32-bit build the sizes coincide, which is why it survived upstream. Also widens `rds_raw_data.data` to 148 so the declaration matches `struct rds_raw_t`. That one is cosmetic, not a fix: tail padding makes both structs 156 bytes either way, and `FM_IOCTL_RDS_GET_LOG` is declared but never called. |
| `sensors_multihal_vendor_type.patch` | `hardware/interfaces` | Xiaomi's sensor stack emits vendor sensor type **75**, below `DEVICE_PRIVATE_BASE` (65536). Four places assert that anything unrecognised must be at or above that line, and `CHECK_GE` is `LOG(FATAL)`: `aidl/convert/convert.cpp:286` and `:493`, and `aidl/default/multihal/ConvertUtils.cpp:229` and `:411`. Each sits at the top of a `default:` arm whose body is a plain `memcpy` of the raw values, i.e. the code already handles an arbitrary type, so the assert guards nothing and only decides which process dies. `ConvertUtils.cpp` kills `android.hardware.sensors-service.xiaomi-multihal`, which init restarts into the same event, so every tombstone reads `Process uptime: 0s`. `convert.cpp:286` is worse: it runs inside **system_server**'s SensorService thread, so a single type-75 event aborts system_server and the whole UI restarts to the boot animation without the bootloader being involved. Observed 2026-08-21, with a `com.android.bluetooth` abort alongside it as collateral of the restart. Reported downstream as issue #1. |
| `codec2_mtk_dequeue_fence_leak.patch` | `frameworks/av` | The MediaTek Codec2 HAL (`android.hardware.media.c2@1.2-mediatek`) leaks the release fence that `dequeueBuffer` hands it: one `sync_file` per displayed frame, never closed. At 30 fps it reaches the process's 32768-fd limit after about 18 minutes of video, then aborts (`HidlSupport: Failed to clone native_handle in hidl_handle: Too many open files`) and restarts, killing the app's decoder (`DEAD_OBJECT`). In YouTube Shorts this shows as the picture jumping to the next clip while the captions stay. The patch wraps the producer passed to the HAL in `client.cpp` so that `dequeueBuffer` waits on the fence on the framework side and gives the HAL no fence to leak. Verified 2026-11-22: HAL fd count flat at about 160 with no `sync_file` entries while Shorts play, and 20+ minutes of Shorts with no skip. If `dup()` of the fence fails, the HAL's original output is passed through untouched, so the HAL is never told there is no fence without the wait having happened. |

## Upstreaming status

`bluetooth_mtk_sniff_subrating.patch` is not upstreamable as written — it hard
disables the feature for everyone. The upstreamable version gates it on a
soong config or a `bluetooth.core.classic.*` sysprop set from `device.mk`,
matching the existing knobs in `btm_inq.cc`. Arguably AOSP should also not
abort here: the controller returned a valid error, only in the wrong event
form, and `hci_layer.cc` already has a `WaitingFor::STATUS_OR_COMPLETE` mode
that tolerates both. There is a second AOSP bug visible in the same trace —
`acl_peer_supports_sniff_subrating()` is queried before the remote feature read
completes, and logs "remote feature read is incomplete".

`bluetooth_mtk_stray_command_response.patch` relaxes a deliberate upstream
assertion: AOSP treats any response it was not waiting for as a desynchronised
controller and restarts the stack. An upstreamable version would keep that as
the default and make dropping the event opt-in through a
`bluetooth.core.*` sysprop set from `device.mk`.

`bluetooth_a2dp_reconnect_after_profile_drop.patch` is cleanly upstreamable and
is the strongest candidate of the set: it touches shared AOSP code only, carries
nothing device-specific, and reuses the existing `mA2dpRetrySet` /
`mHeadsetRetrySet` guards rather than adding a new retry mechanism, so it cannot
loop — a device is retried at most once until the profile connects again. It
also does not fight a deliberate disconnect: tearing down the device from
Settings disconnects every profile, `handleAllProfilesDisconnected()` then
returns `true`, and the retry is skipped. Worth checking against upstream before
proposing, in case Google has since addressed this behind a flag.

`fmradio_rds_lp64_struct.patch` is cleanly upstreamable and should go up: it is a plain kernel-ABI correctness fix in shared AOSP/LineageOS code, with no device-specific content. Any 64-bit MediaTek device using this JNI is likely affected the same way, though that has not been checked.

`livedisplay_sysfs_se_value.patch` is genuinely upstreamable once the
device-specific hardcoded cflags are replaced by soong config values set from
`device.mk`.

`wifi_mtk_configurechip_quirk.patch` is at the wrong layer. It belongs in
`hardware/mediatek/libwifi-hal-wrapper`, which already carries soong knobs for
MTK ABI divergence, rather than in the framework where it affects every device.

`connectivity_android16_on_kernel414.patch` is the hard case: it relaxes checks
Google added deliberately. Note that LineageOS already ships an equivalent
relaxation for the 25Q4/5.10 gate in the same file, and that `davinci` runs
official LineageOS 23.2 on 4.14.357-openela with an unmodified Connectivity
module. That strongly suggests most of this patch is a symptom of our stale
4.14.186 base rather than of 4.14 itself, and that an openela stable bump might
remove the need for it. Revert and retest after that bump before proposing
anything upstream.
