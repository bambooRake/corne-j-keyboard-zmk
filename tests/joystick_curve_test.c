#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include "../src/joystick_curve.h"

int main(void) {
    int16_t r = 0;
    assert(corne_joystick_curve(0, &r) == 0);
    assert(corne_joystick_curve(5, NULL) == 2);
    assert(corne_joystick_curve(10, NULL) == 6);
    assert(corne_joystick_curve(15, NULL) == 15);
    assert(corne_joystick_curve(20, NULL) == 60);
    for (int i = 1; i <= 20; i++) {
        assert(corne_joystick_curve(-i, NULL) == -corne_joystick_curve(i, NULL));
        assert(corne_joystick_curve(i, NULL) >= corne_joystick_curve(i - 1, NULL));
    }
    int total = 0;
    for (int i = 0; i < 100; i++) total += corne_joystick_curve(1, &r);
    assert(total == 40);
    r = 3999;
    assert(corne_joystick_curve(-1, &r) == 0 && r < 0);
    assert(corne_joystick_curve(INT32_MAX, &r) == INT16_MAX && r == 0);
    return 0;
}
