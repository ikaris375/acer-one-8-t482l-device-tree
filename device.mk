LOCAL_PATH := device/acer/t482l

# Acer One 8 T4-82L device configuration.
$(call inherit-product, frameworks/native/build/phone-xhdpi-2048-dalvik-heap.mk)
$(call inherit-product, vendor/acer/AcerOne8T482L/AcerOne8T482L-vendor.mk)
LOCAL_PATH := device/acer/t482l

PRODUCT_CHARACTERISTICS := tablet
PRODUCT_AAPT_CONFIG := normal large xlarge
PRODUCT_AAPT_PREF_CONFIG := 213dpi
DEVICE_PACKAGE_OVERLAYS += $(LOCAL_PATH)/overlay

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/rootdir/etc/fstab.mt6761:root/fstab.mt6761 \
    $(LOCAL_PATH)/rootdir/etc/fstab.mt6761:root/fstab.mt8766 \
    $(LOCAL_PATH)/rootdir/etc/fstab.mt6761:$(TARGET_COPY_OUT_RAMDISK)/fstab.mt6761 \
    $(LOCAL_PATH)/rootdir/etc/fstab.mt6761:$(TARGET_COPY_OUT_RAMDISK)/fstab.mt8766 \
    $(LOCAL_PATH)/rootdir/etc/fstab.mt6761:$(TARGET_COPY_OUT_VENDOR)/etc/fstab.mt6761 \
    $(LOCAL_PATH)/rootdir/etc/fstab.mt6761:$(TARGET_COPY_OUT_VENDOR)/etc/fstab.mt8766 \
    $(LOCAL_PATH)/rootdir/etc/init.t482l.mainline.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.t482l.mainline.rc \
    frameworks/native/data/etc/android.hardware.wifi.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.xml \
    frameworks/native/data/etc/android.hardware.wifi.direct.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.direct.xml \
    frameworks/native/data/etc/android.hardware.bluetooth.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.bluetooth.xml \
    frameworks/native/data/etc/android.hardware.bluetooth_le.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.bluetooth_le.xml \
    frameworks/native/data/etc/android.hardware.usb.host.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.usb.host.xml \
    frameworks/native/data/etc/android.hardware.usb.accessory.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.usb.accessory.xml \
    frameworks/native/data/etc/android.hardware.camera.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.xml \
    frameworks/native/data/etc/android.hardware.camera.front.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.front.xml

PRODUCT_PACKAGES += \
    android.hardware.keymaster@4.0-service \
    android.hardware.gatekeeper@1.0-service.software \
    android.hardware.health@2.1-service \
    android.hardware.health@2.1-impl \
    android.hardware.light@2.0-service \
    android.hardware.light@2.0-impl \
    android.hardware.audio.service \
    android.hardware.audio@7.0-impl \
    android.hardware.audio.effect@7.0-impl \
    audio.primary.mt6761 \
    android.hardware.graphics.allocator@2.0-service \
    android.hardware.graphics.allocator@2.0-impl \
    android.hardware.graphics.mapper@2.0-impl-2.1 \
    android.hardware.graphics.composer@2.1-service \
    libdrm.vendor \
    libnl.vendor \
    android.hardware.drm@1.1.vendor \
    android.hardware.gnss@2.0.vendor \
    libhidltransport.vendor \
    libhwbinder.vendor \
    android.hardware.drm@1.0.vendor \
    android.hardware.power@1.0.vendor \
    android.hardware.radio@1.2.vendor \
    libdumpstateutil.vendor \
    libssl.vendor \
    libutilscallstack.vendor \
    android.hardware.drm@1.2.vendor \
    android.hidl.allocator@1.0.vendor \
    libion.vendor \
    libprotobuf-cpp-lite.vendor \
    android.hardware.power-service.example \
    android.hardware.drm-service.clearkey \
    android.hardware.bluetooth@1.0.vendor \
    android.hardware.wifi@1.0.vendor \
    android.hardware.wifi@1.1.vendor \
    android.hardware.wifi@1.2.vendor \
    android.hardware.wifi@1.3.vendor \
    libwifi-system-iface.vendor \
    wpa_supplicant \
    android.hardware.camera.provider@2.4.vendor \
    android.hardware.camera.device@3.2.vendor \
    android.hardware.camera.common@1.0.vendor \
    android.hardware.camera.metadata@3.2.vendor \
    libcamera_metadata.vendor \
    android.hardware.audio.common@5.0.vendor \
    android.hardware.bluetooth.audio@2.0.vendor \
    libcam_propertymap_shim \
    libladder

PRODUCT_OTA_ENFORCE_VINTF_KERNEL_REQUIREMENTS := false
