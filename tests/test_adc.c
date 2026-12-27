#include "../demos/02_adc_multi_key/key_decoder.h"
#include <assert.h>
#include <stdio.h>

static uint16_t input[ADC_TEST_LENGTH];

static void fill(uint16_t value)
{
    for (int i = 0; i < ADC_TEST_LENGTH; ++i) input[i] = value;
}

int main(void)
{
    KeyState state = {0};
    assert(!DecodeKey(NULL, input, ADC_TEST_LENGTH));
    assert(!DecodeKey(&state, NULL, ADC_TEST_LENGTH));
    assert(!DecodeKey(&state, input, 0));
    fill(280);
    assert(!DecodeKey(&state, input, ADC_TEST_LENGTH - 1));
    assert(!DecodeKey(&state, input, ADC_TEST_LENGTH + 1));
    input[15] = 4096;
    assert(!DecodeKey(&state, input, ADC_TEST_LENGTH));
    puts("PASS  INPUT   invalid length, null pointers, out-of-range sample");

    for (unsigned code = 0; code < 4096; ++code) {
        KeyState fresh = {0};
        fill((uint16_t)code);
        double v = code * 7.2 / 4096;
        KeyEvent expected = (v > .4 && v < .6) ? KEY_EVENT_S1 :
                            (v > .8 && v < 1.1) ? KEY_EVENT_S2 :
                            (v > .01 && v < .3) ? KEY_EVENT_S3 : KEY_EVENT_NONE;
        assert(DecodeKey(&fresh, input, ADC_TEST_LENGTH) == expected);
    }
    puts("PASS  ADC     all 4,096 uniform 12-bit inputs");

    fill(280);
    input[3] = 0;
    input[30] = 4095;
    assert(DecodeKey(&state, input, ADC_TEST_LENGTH) == KEY_EVENT_S1);
    assert(DecodeKey(&state, input, ADC_TEST_LENGTH) == KEY_EVENT_NONE);
    fill(500);
    assert(!DecodeKey(&state, input, ADC_TEST_LENGTH));
    fill(1800);
    assert(!DecodeKey(&state, input, ADC_TEST_LENGTH));
    fill(500);
    assert(DecodeKey(&state, input, ADC_TEST_LENGTH) == KEY_EVENT_S2);
    puts("PASS  EVENTS  two extreme outliers, hold, release, next press");
    return 0;
}
