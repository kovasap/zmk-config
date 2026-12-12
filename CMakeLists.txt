if(CONFIG_ZMK_USB_WAKE_COMBO AND CONFIG_ZMK_USB AND CONFIG_USB_DEVICE_REMOTE_WAKEUP AND (NOT CONFIG_ZMK_SPLIT OR CONFIG_ZMK_SPLIT_ROLE_CENTRAL))
    target_sources(app PRIVATE src/usb_wake.c)
    zephyr_ld_options(-Wl,--wrap=usb_wakeup_request)
endif()
