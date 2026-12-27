WIFI_AIC8800_VENDOR_SITE_METHOD = local
WIFI_AIC8800_VENDOR_SITE = $(BR2_EXTERNAL_THINGINO_PATH)/package/wifi-aic8800-vendor
WIFI_AIC8800_VENDOR_VERSION = local

WIFI_AIC8800_VENDOR_LICENSE = Proprietary
WIFI_AIC8800_VENDOR_REDISTRIBUTE = NO

# The prebuilt driver keeps its vendor module name; the package only adds
# the warn shim built from source plus the small userspace tools.
AIC8800_VENDOR_MODULE_NAME = aic8800_netdrv

WIFI_AIC8800_VENDOR_MODULE_SUBDIRS = files/warn_shim

# Preserve the wireless kernel configuration used by the previous working
# vendor-driver image. The binary module's compile-time assumptions are not
# available; this does not add the unused WPA supplicant userland.
define WIFI_AIC8800_VENDOR_LINUX_CONFIG_FIXUPS
	$(call KCONFIG_ENABLE_OPT,CONFIG_WLAN)
	$(call KCONFIG_ENABLE_OPT,CONFIG_WIRELESS)
	$(call KCONFIG_SET_OPT,CONFIG_CFG80211,y)
	$(call KCONFIG_SET_OPT,CONFIG_MAC80211,y)
	$(call KCONFIG_ENABLE_OPT,CONFIG_MAC80211_RC_MINSTREL)
	$(call KCONFIG_ENABLE_OPT,CONFIG_MAC80211_RC_MINSTREL_HT)
	$(call KCONFIG_ENABLE_OPT,CONFIG_MAC80211_RC_DEFAULT_MINSTREL)
	$(call KCONFIG_SET_OPT,CONFIG_MAC80211_RC_DEFAULT,"minstrel_ht")
endef

define WIFI_AIC8800_VENDOR_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) -Wall -Wextra -o $(@D)/aiccmd \
		$(@D)/files/aiccmd.c $(TARGET_LDFLAGS)
	$(TARGET_CC) $(TARGET_CFLAGS) -Wall -Wextra -o $(@D)/aic_gate_keepalive \
		$(@D)/files/aic_gate_keepalive.c $(TARGET_LDFLAGS)
endef

define WIFI_AIC8800_VENDOR_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/files/aic8800_netdrv.ko \
		$(TARGET_DIR)/usr/lib/modules/$(LINUX_VERSION_PROBED)/extra/aic8800_netdrv.ko
	$(INSTALL) -D -m 0755 $(@D)/aiccmd \
		$(TARGET_DIR)/usr/sbin/aiccmd
	$(INSTALL) -D -m 0755 $(@D)/aic_gate_keepalive \
		$(TARGET_DIR)/usr/sbin/aic_gate_keepalive
	$(INSTALL) -D -m 0755 $(WIFI_AIC8800_VENDOR_PKGDIR)/files/aic_wifi_up.sh \
		$(TARGET_DIR)/usr/sbin/aic_wifi_up.sh
endef

$(eval $(kernel-module))
$(eval $(generic-package))
