/*
 * キー入力の直後はオートマウスレイヤー（AML）に入らないようにする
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

/* 最後のキー入力からこの時間（ms）は AML に入らない */
#define AM_REQUIRE_PRIOR_IDLE_MS 200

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
    /* すでに AML に入っているときは何もしない（止めると AML が外れるため） */
    if (pmw3610_runtime_automouse_active()) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    pmw3610_runtime_set_automouse(false, nakano_setting_get(NS_TB_AM_MS));
    k_work_reschedule(&am_idle_work, K_MSEC(AM_REQUIRE_PRIOR_IDLE_MS));
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(nakano_am_idle, am_idle_listener);
ZMK_SUBSCRIPTION(nakano_am_idle, zmk_keycode_state_changed);
#endif
