/*
 * キー入力の直後はオートマウスレイヤー（AML）に入らないようにする
 * （ZMK の temp-layer の require-prior-idle-ms と同じ考え方）
 *
 * SPDX-License-Identifier: MIT
 */
#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>

#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/keys.h>

#include "cfg_settings.h"

#if DT_NODE_EXISTS(DT_NODELABEL(trackball)) && DT_NODE_HAS_COMPAT(DT_NODELABEL(trackball), nakano_pmw3610)
#include <pmw3610_runtime.h>

static void am_idle_restore(struct k_work *work) {
    pmw3610_runtime_set_automouse(nakano_setting_get(NS_TB_AM_ON) != 0,
                                  nakano_setting_get(NS_TB_AM_MS));
}

static K_WORK_DELAYABLE_DEFINE(am_idle_work, am_idle_restore);

static int am_idle_listener(const zmk_event_t *eh) {
    const struct zmk_keycode_state_changed *ev = as_zmk_keycode_state_changed(eh);

    /* 押したときだけ。Ctrl や Shift などの修飾キーは数えない */
    if (ev == NULL || !ev->state || is_mod(ev->usage_page, ev->keycode)) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    /* すでに AML に入っているときは何もしない（止めると AML が外れてしまうため） */
    if (pmw3610_runtime_automouse_active()) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    int32_t idle_ms = nakano_setting_get(NS_TB_AM_IDLE); /* 0 = 使わない */
    if (idle_ms <= 0) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    pmw3610_runtime_set_automouse(false, nakano_setting_get(NS_TB_AM_MS));
    k_work_reschedule(&am_idle_work, K_MSEC(idle_ms));
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(nakano_am_idle, am_idle_listener);
ZMK_SUBSCRIPTION(nakano_am_idle, zmk_keycode_state_changed);
#endif
