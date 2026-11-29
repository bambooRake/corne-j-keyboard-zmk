#include <assert.h>
#include "../src/joystick_stillness.h"

int main(void) {
    struct corne_joystick_stillness s = {0};
    /* A small sustained offset, including measured sensor noise, stops after 300ms. */
    for (int t = 0; t < 300; t += 10) {
        assert(corne_stillness_filter(&s, 0, (t % 20) ? 16 : 15, t) != 0);
    }
    assert(corne_stillness_filter(&s, 0, 16, 300) == 0);
    /* Moving the other axis must not restart a previously muted drift. */
    assert(corne_stillness_filter(&s, 1, 40, 305) == 40);
    assert(corne_stillness_filter(&s, 0, 16, 306) == 0);
    /* A meaningful change immediately resumes movement. */
    assert(corne_stillness_filter(&s, 0, 20, 310) == 20);
    /* Large held deflections continue indefinitely. */
    for (int t = 320; t < 4000; t += 10) {
        assert(corne_stillness_filter(&s, 0, 40, t) == 40);
    }
    /* Activity on either axis prevents suppressing the other axis. */
    struct corne_joystick_stillness diagonal = {0};
    for (int t = 0; t < 1300; t += 10) {
        assert(corne_stillness_filter(&diagonal, 0, 12, t) == 12);
        assert(corne_stillness_filter(&diagonal, 1, 30, t) == 30);
    }
    /* A new event following an idle gap is never immediately suppressed. */
    assert(corne_stillness_filter(&s, 0, 16, 5000) == 16);
    /* Cursor thresholds: right 180mV, up 120mV, left/down 50mV,
     * including the right side's existing 10mV deadzone. */
    assert(corne_cursor_deadzone(0, 17) == 0);
    assert(corne_cursor_deadzone(0, 18) == 1);
    assert(corne_cursor_deadzone(0, -4) == 0);
    assert(corne_cursor_deadzone(0, -5) == -1);
    assert(corne_cursor_deadzone(1, -11) == 0);
    assert(corne_cursor_deadzone(1, -12) == -1);
    assert(corne_cursor_deadzone(1, 4) == 0);
    assert(corne_cursor_deadzone(1, 5) == 1);
    assert(corne_scroll_deadzone(0, 20) == 0);
    assert(corne_scroll_deadzone(0, 25) == 5);
    assert(corne_scroll_deadzone(0, -25) == -5);
    assert(corne_scroll_deadzone(1, -20) == -6);
    return 0;
}
