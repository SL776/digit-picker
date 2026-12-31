#include "digit_model.h"
#include <stdio.h>

static int failures = 0;

static void check(int cond, const char *msg)
{
    if (cond) {
        printf("ok %s\n", msg);
    } else {
        printf("FAIL %s\n", msg);
        failures++;
    }
}

int main(void)
{
    digit_state_t d;

    digit_init(&d);
    check(digit_value(&d) == 0, "init to 0");

    for (int i = 0; i < 9; i++) digit_up(&d);
    check(digit_value(&d) == 9, "nine ups reach 9");

    digit_up(&d);
    check(digit_value(&d) == 0, "up from 9 wraps to 0");

    digit_down(&d);
    check(digit_value(&d) == 9, "down from 0 wraps to 9");

    digit_down(&d);
    check(digit_value(&d) == 8, "down from 9 goes to 8");

    digit_init(&d);
    for (int i = 0; i < 10; i++) digit_up(&d);
    check(digit_value(&d) == 0, "ten ups cycle back to 0");

    digit_init(&d);
    for (int i = 0; i < 10; i++) digit_down(&d);
    check(digit_value(&d) == 0, "ten downs cycle back to 0");

    digit_init(&d);
    digit_set(&d, 6);
    check(digit_value(&d) == 6, "remote digit set");
    digit_set(&d, 99);
    check(digit_value(&d) == 9, "oversize remote digit clamped to 9");

    if (failures) {
        printf("%d checks failed\n", failures);
        return 1;
    }
    printf("all digit model tests passed\n");
    return 0;
}
