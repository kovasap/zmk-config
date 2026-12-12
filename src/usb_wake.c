#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/usb/usb_device.h>

#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/usb.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define WAKE_KEY_1 CONFIG_ZMK_USB_WAKE_KEY_POS_1
#define WAKE_KEY_2 CONFIG_ZMK_USB_WAKE_KEY_POS_2
#define WAKE_MASK (BIT64(WAKE_KEY_1) | BIT64(WAKE_KEY_2))

extern int __real_usb_wakeup_request(void);

/*
 * Intercept ZMK's automatic usb_wakeup_request() calls (e.g. from usb_hid.c)
 * so ordinary keypresses while the USB host is suspended do not wake the PC.
 */
int __wrap_usb_wakeup_request(void) {
    return 0;
}

static uint64_t suspended_held_mask = 0;

static int usb_wake_position_listener(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *ev = as_zmk_position_state_changed(eh);
    if (ev == NULL) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    if (zmk_usb_get_status() != USB_DC_SUSPEND ||
        zmk_endpoints_selected().transport != ZMK_TRANSPORT_USB) {
        suspended_held_mask = 0;
        return ZMK_EV_EVENT_BUBBLE;
    }

    if (ev->position != WAKE_KEY_1 && ev->position != WAKE_KEY_2) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    uint64_t prev_mask = suspended_held_mask;
    if (ev->state) {
        suspended_held_mask |= BIT64(ev->position);
    } else {
        suspended_held_mask &= ~BIT64(ev->position);
    }

    if ((prev_mask & WAKE_MASK) != WAKE_MASK &&
        (suspended_held_mask & WAKE_MASK) == WAKE_MASK) {
        int err = __real_usb_wakeup_request();
        if (err < 0) {
            LOG_WRN("USB remote wakeup request failed: %d", err);
        }
    }

    return ZMK_EV_EVENT_HANDLED;
}

ZMK_LISTENER(usb_wake, usb_wake_position_listener);
ZMK_SUBSCRIPTION(usb_wake, zmk_position_state_changed);
