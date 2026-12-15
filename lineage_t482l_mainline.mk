#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)
$(call inherit-product, vendor/lineage/config/common_full_phone.mk)
$(call inherit-product, device/acer/t482l_mainline/device.mk)

PRODUCT_NAME := lineage_t482l_mainline
PRODUCT_DEVICE := t482l_mainline
PRODUCT_BRAND := Acer
PRODUCT_MODEL := Acer One 8 T4-82L
PRODUCT_MANUFACTURER := Acer
PRODUCT_GMS_CLIENTID_BASE := android-acer
