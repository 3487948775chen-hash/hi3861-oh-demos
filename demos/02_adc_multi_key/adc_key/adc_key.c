#include <stdio.h>
#include <hi_types_base.h>
#include <hi_io.h>
#include <hi_gpio.h>
#include <hi_adc.h>
#include <hi_stdlib.h>
#include "iot_gpio.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "../key_decoder.h"

static KeyEvent ReadKey(void)
{
    static KeyState state;
    uint16_t samples[ADC_TEST_LENGTH];
    for (size_t i = 0; i < ADC_TEST_LENGTH; ++i) {
        hi_u16 sample;
        if (hi_adc_read(HI_ADC_CHANNEL_2, &sample, HI_ADC_EQU_MODEL_1,
                        HI_ADC_CUR_BAIS_DEFAULT, 0) != HI_ERR_SUCCESS) {
            return KEY_EVENT_NONE;
        }
        samples[i] = sample;
    }
    return DecodeKey(&state, samples, ADC_TEST_LENGTH);
}

void my_gpio_isr_demo(void *arg)
{
    (void)arg;
    (void)hi_gpio_init();
    hi_io_set_func(HI_IO_NAME_GPIO_5, HI_IO_FUNC_GPIO_5_GPIO);
    if (hi_gpio_set_dir(HI_GPIO_IDX_5, HI_GPIO_DIR_IN) != HI_ERR_SUCCESS) return;
    for (;;) {
        KeyEvent key = ReadKey();
        if (key != KEY_EVENT_NONE) printf("KEY_EVENT_S%d\r\n", (int)key);
        osDelay(5);
    }
}

void key_demo(void)
{
    osThreadAttr_t attr = {0};
    attr.name = "KeyTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 2048;
    attr.priority = 26;
    if (osThreadNew((osThreadFunc_t)my_gpio_isr_demo,NULL, &attr) == NULL){
        printf("[key_demo] Failed to create KeyTask!\n");
    }
}
SYS_RUN(key_demo);
