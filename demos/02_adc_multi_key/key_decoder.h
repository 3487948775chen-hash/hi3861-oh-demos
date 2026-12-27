#ifndef HI3861_KEY_DECODER_H
#define HI3861_KEY_DECODER_H
#include <stdint.h>
#include <stddef.h>

enum { ADC_TEST_LENGTH = 64 };
typedef enum { KEY_EVENT_NONE, KEY_EVENT_S1, KEY_EVENT_S2, KEY_EVENT_S3 } KeyEvent;
typedef struct { int held; } KeyState;

/* ADC range 0..4095. Compare fixed-point millivolts without rounding. */
static inline KeyEvent DecodeKey(KeyState *state, const uint16_t *samples, size_t count)
{
    if (!state || !samples || count != ADC_TEST_LENGTH) return KEY_EVENT_NONE;
    uint32_t sum = 0, low = 4095, high = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t raw = samples[i];
        if (raw > 4095) return KEY_EVENT_NONE;
        if (raw < low) low = raw;
        if (raw > high) high = raw;
        sum += raw;
    }
    /* Remove one high and one low reading before averaging the rest. */
    uint32_t level = (sum - low - high) * 7200u;
    const uint32_t denominator = (ADC_TEST_LENGTH - 2u) * 4096u;
    if (level > 3000u * denominator) state->held = 0;
    if (state->held) return KEY_EVENT_NONE;
    KeyEvent key = KEY_EVENT_NONE;
    if (level > 400u * denominator && level < 600u * denominator) key = KEY_EVENT_S1;
    if (level > 800u * denominator && level < 1100u * denominator) key = KEY_EVENT_S2;
    if (level > 10u * denominator && level < 300u * denominator) key = KEY_EVENT_S3;
    if (key != KEY_EVENT_NONE) state->held = 1;
    return key;
}
#endif
