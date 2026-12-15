# Acer One 8 T4-82L (`t482l_mainline`)

Device-specific mainline LineageOS tree built on top of `device/mainline/common`.

## Hardware
- **SoC:** MediaTek MT6761 (Helio A22, 4x Cortex-A53)
- **GPU:** PowerVR Rogue GE8300 (`pvrsrvkm`)
- **Display:** 800x1280 MIPI-DSI (`ili9881c`)
- **Kernel:** `acer-kernel-mainline` (Linux `6.5.0-rc3`)
- **Bootloader:** Stock MediaTek LK (`lk.bin`, boot header v2; sets `ro.hardware=mt8766`)

## Kernel patches
Apply the patches in `device/mainline/common/docs/KERNEL_PATCHES.md` as needed (note: `CONFIG_ASHMEM=y` is already enabled in `acer-kernel-mainline`, so `use_memfd.rc` is not required).
