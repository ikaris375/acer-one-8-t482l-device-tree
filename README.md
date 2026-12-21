# Acer One 8 T4-82L (`t482l`) — LineageOS 23.0

LineageOS 23.0 (Android 16) device tree for Acer One 8 T4-82L (`t482l`) with mainline Linux `6.5.0-rc3`.

## Hardware
- **SoC:** MediaTek MT6761 (Helio A22, 4x Cortex-A53)
- **GPU:** PowerVR Rogue GE8300 (`pvrsrvkm`)
- **Display:** 800x1280 MIPI-DSI (`ili9881c` / `mediatek-drm`)
- **Kernel:** [`ikaris375/acer-one-8-t482l-mainline-kernel`](https://github.com/ikaris375/acer-one-8-t482l-mainline-kernel) (`main`, Linux `6.5.0-rc3`)
- **Vendor:** [`ikaris375/acer-t482l-vendor`](https://github.com/ikaris375/acer-t482l-vendor) (`lineage-23.0-mainline`)
- **Bootloader:** Stock MediaTek LK (`lk.bin`, boot header v2; sets `ro.hardware=mt8766`)

## Partition Layout & Bring-up Notes
- **Dynamic Partitions (`super`):** Split logical `system`, `vendor`, and `product` partitions inside `main` (`BOARD_MAIN_PARTITION_LIST := system vendor product`, `fstab.mt6761` / `fstab.mt8766`).
- **DTB:** Single `acer_t482l.dtb` via `BOARD_PREBUILT_DTBIMAGE_DIR`.
- **Display/GPU:** `mediatek-drm` on `/dev/dri/card1` (when `pvrsrvkm` registers `card0`), `firmware_class.path=/vendor/firmware` (kernel cmdline + `early-init` sysfs fallback for `/vendor/firmware/rgx.fw`), `vendor.mediatek.hardware.gpu@1.0::IGraphicExt/default`, `service.sf.prime_shader_cache=0`, `libutilscallstack.vendor`, `libion.vendor`, and `libladder/` C stub (replacing prebuilt VNDK 29 `libladder.so` so `libEGL_mtk.so` links against Android 16's `libunwindstack.so`).
- **HALs:** Source-built `keymaster@4.0`, `gatekeeper@1.0-service.software`, `health@2.1` (`service` + `impl`), `light@2.0`, `power-service.example` (AIDL), `audio@7.0` + `audio.primary.default`, graphics `allocator@2.0` / `mapper@2.0` / `composer@2.1`, and `.vendor` compat libs (`libdrm.vendor`, `libnl.vendor`, `libion.vendor`, `libprotobuf-cpp-lite.vendor`, `libhidltransport.vendor`, `libhwbinder.vendor`, `libwifi-system-iface.vendor`, `android.hardware.bluetooth@1.0.vendor`, `android.hardware.wifi@1.{0,1,2,3}.vendor`, `android.hardware.drm@1.{0,1,2}.vendor`, `android.hardware.gnss@2.0.vendor`, `android.hidl.allocator@1.0.vendor`, etc.); `phone-xhdpi-2048-dalvik-heap.mk`, `common_mini_tablet.mk`, `1 GiB` LZ4 `zram0` (`vm.swappiness=100`), LMKD tuning, and disabled blurs/Vulkan for 2 GB RAM + GApps.
- **Vendor fstab:** `device.mk` installs `fstab.mt6761` to `$(TARGET_COPY_OUT_VENDOR)/etc/fstab.{mt6761,mt8766}` (as well as `root/` and `ramdisk/`), replacing the stock vendor fstabs so `zram0` and `/data/cache` `fscrypt` work cleanly. `userdata` includes `latemount` so `mount_all --early` skips `/data` and `mount_all --late` sets `ro.crypto.state=encrypted` (preventing `PackageManager` `migrateAppData` `EXDEV` errors on `LatinIME` / `SystemUI`).
- **Connectivity permissions & Wi-Fi:** `device.mk` installs `android.hardware.wifi.xml`, `android.hardware.wifi.direct.xml`, `android.hardware.bluetooth.xml`, and `android.hardware.bluetooth_le.xml` to `$(TARGET_COPY_OUT_VENDOR)/etc/permissions/`, and builds `wpa_supplicant` (started via `service wpa_supplicant` AIDL in `init.t482l.mainline.rc`). `BoardConfig.mk` sets `BOARD_WPA_SUPPLICANT_DRIVER := NL80211`, `WPA_SUPPLICANT_VERSION := VER_0_8_X`, and `WIFI_DRIVER_*` flags for `/dev/wmtWifi`, while `libwifi-hal.so` comes from the vendor prebuilt (`t482l_vendor_libwifi-hal` -> `libwifi-hmt.so` in `vendor/acer/AcerOne8T482L`, avoiding AOSP's `libwifi-hal-fallback` stub). `hostapd` / `hostapd_cli` also come from vendor prebuilts.
- **Navigation bar & gestures:** `overlay/frameworks/base/core/res/res/values/config.xml` enables `config_showNavigationBar` (`true`) and `vendor.prop` sets `qemu.hw.mainkeys=0`, enabling both 3-button navigation, edge-back gestures, and the System navigation settings menu.
- **SELinux:** `sepolicy/vendor/` (`BOARD_VENDOR_SEPOLICY_DIRS`) labels `/dev/dri/*` and `/dev/pvr_sync` (`gpu_device`), `/sys/devices/platform/soc/14014000.dsi/14014000.dsi.0/leds` (`sysfs_leds`), `/dev/{stpbt,stpwmt,wmtdetect,wmtWifi}`, and vendor HAL binaries (`wifi`, `bluetooth`, `gnss`, `gpu`).
