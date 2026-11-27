/* Central -> left activity sync. Each half's idle/sleep timer (zmk/app/src/activity.c)
 * only sees its own activity; left keys reach the central, but right keys/trackball
 * never reach the left. On central activity, run &wake (left overlay) on the left,
 * at most once per THROTTLE_MS, so both halves idle and sleep together. */

#include <zephyr/kernel.h>
#include <zephyr/input/input.h>

#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/split/central.h>

#define THROTTLE_MS 1000
#define LEFT_SOURCE 0 /* only peripheral */

static int64_t last_sent = -THROTTLE_MS;

static void send_wake(struct k_work *work) {
    struct zmk_behavior_binding binding = {.behavior_dev = "wake"}; /* <= 8 chars over BLE */
    struct zmk_behavior_binding_event event = {
        .position = 0, .timestamp = k_uptime_get(), .source = LEFT_SOURCE};
    /* Fails harmlessly (logged) while the left is disconnected or asleep. */
    zmk_split_central_invoke_behavior(LEFT_SOURCE, &binding, event, true);
}

static K_WORK_DEFINE(wake_work, send_wake);

static void note_activity(void) {
    int64_t now = k_uptime_get();
    if (now - last_sent >= THROTTLE_MS) {
        last_sent = now;
        k_work_submit(&wake_work);
    }
}

/* Trackball (and any other input) on the central; fires at 125 Hz, so keep it cheap. */
static void on_input(struct input_event *ev, void *user_data) { note_activity(); }
INPUT_CALLBACK_DEFINE(NULL, on_input, NULL);

/* Keys (also echoes of left keys; harmless at this rate). */
static int on_position(const zmk_event_t *eh) {
    note_activity();
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(activity_sync, on_position);
ZMK_SUBSCRIPTION(activity_sync, zmk_position_state_changed);
