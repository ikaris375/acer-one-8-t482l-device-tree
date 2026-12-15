#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

DEVICE_PATH := device/acer/t482l_mainline

# Remove this as soon as initial bringup (Stage 7) is complete.
TARGET_INITIAL_BRINGUP := true

# Device characteristics & display
PRODUCT_CHARACTERISTICS := tablet
PRODUCT_AAPT_CONFIG := normal large xlarge
PRODUCT_AAPT_PREF_CONFIG := 213dpi
TARGET_SCREEN_WIDTH := 800
TARGET_SCREEN_HEIGHT := 1280
TARGET_OTA_ASSERT_DEVICE := t482l,t482l_mainline,T482L

# Shipping / VINTF levels (6.5.0-rc3 non-ACK kernel)
PRODUCT_SHIPPING_API_LEVEL := 29
PRODUCT_OTA_ENFORCE_VINTF_KERNEL_REQUIREMENTS := false

# Dalvik heap (2 GiB RAM)
$(call inherit-product, frameworks/native/build/tablet-7in-hdpi-2048-dalvik-heap.mk)

# Optional mainline HAL selections
TARGET_AUDIO_HAL := mainline
TARGET_SENSORS_HAL := mainline
TARGET_CAMERA_PROVIDER_HAL := mainline
TARGET_HAS_VIBRATOR := false
TARGET_HEALTH_HAL := default-aidl

# NOTE: When moving from bringup (swiftshader + drmfb-composer) to PowerVR GE8300:
#   TARGET_GRAPHICS := none
#   TARGET_GRAPHICS_ALLOCATOR_HAL := none
#   TARGET_GRAPHICS_COMPOSER_HAL := none
# and include the PVR + gralloc.mt6761 + hwcomposer.drm packages below.

# Inherit from mainline/common
$(call inherit-product, device/mainline/common/mainline_common.mk)

# Inherit device-specific vendor blobs (PowerVR GE8300, firmware, keymaster)
$(call inherit-product, vendor/acer/AcerOne8T482L/AcerOne8T482L-vendor.mk)

# Soong namespaces
PRODUCT_SOONG_NAMESPACES += \
    $(DEVICE_PATH) \
    vendor/acer/AcerOne8T482L

# Init, ueventd, and fstab (lk.bin sets ro.hardware=mt8766)
PRODUCT_COPY_FILES += \
    $(DEVICE_PATH)/configs/fstab.mt6761:$(TARGET_COPY_OUT_VENDOR)/etc/fstab.mt6761 \
    $(DEVICE_PATH)/configs/fstab.mt6761:$(TARGET_COPY_OUT_VENDOR)/etc/fstab.mt8766 \
    $(DEVICE_PATH)/configs/fstab.mt6761:$(TARGET_COPY_OUT_RAMDISK)/fstab.mt6761 \
    $(DEVICE_PATH)/configs/fstab.mt6761:$(TARGET_COPY_OUT_RAMDISK)/fstab.mt8766 \
    $(DEVICE_PATH)/configs/init.t482l_mainline.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/hw/init.mt6761.rc \
    $(DEVICE_PATH)/configs/init.t482l_mainline.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/hw/init.mt8766.rc \
    $(DEVICE_PATH)/configs/ueventd.t482l_mainline.rc:$(TARGET_COPY_OUT_VENDOR)/etc/ueventd.rc

# Device-specific graphics / security packages
PRODUCT_PACKAGES += \
    android.hardware.keymaster@4.0-service \
    libdrm
