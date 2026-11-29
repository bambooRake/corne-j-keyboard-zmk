#include <assert.h>
#include "../src/joystick_stillness.h"

int main(void) {
    struct corne_joystick_stillness s = {0};
    /* A small sustained offset, including measured sensor noise, stops after 1s. */
    for (int t = 0; t < 1000; t += 10) {
        assert(corne_stillness_filter(&s, 0, (t % 20) ? 16 : 15, t) != 0);
    }
    assert(corne_stillness_filter(&s, 0, 16, 1000) == 0);
    /* Moving the other axis must not restart a previously muted drift. */
    assert(corne_stillness_filter(&s, 1, 40, 1005) == 40);
    assert(corne_stillness_filter(&s, 0, 16, 1006) == 0);
    /* A meaningful change immediately resumes movement. */
    assert(corne_stillness_filter(&s, 0, 20, 1010) == 20);
    /* Large held deflections continue indefinitely. */
    for (int t = 1020; t < 4000; t += 10) {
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
    assert(corne_scroll_deadzone(0, 20) == 0);
    assert(corne_scroll_deadzone(0, 25) == 5);
    assert(corne_scroll_deadzone(0, -25) == -5);
    assert(corne_scroll_deadzone(1, -20) == -6);
    return 0;
}
