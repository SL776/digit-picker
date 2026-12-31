#include "digit_model.h"

void digit_init(digit_state_t *d)
{
    d->digit = DIGIT_MIN;
}

void digit_up(digit_state_t *d)
{
    if (d->digit >= DIGIT_MAX) {
        d->digit = DIGIT_MIN;
    } else {
        d->digit++;
    }
}

void digit_down(digit_state_t *d)
{
    if (d->digit <= DIGIT_MIN) {
        d->digit = DIGIT_MAX;
    } else {
        d->digit--;
    }
}

uint8_t digit_value(const digit_state_t *d)
{
    return d->digit;
}
