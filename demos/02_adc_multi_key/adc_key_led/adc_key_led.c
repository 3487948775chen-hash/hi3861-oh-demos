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

#define LED_GPIO 9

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

void my_gpio_adc_control_demo(void *arg)
{
    (void)arg;
    IotGpioValue ledValue = IOT_GPIO_VALUE1; // 默认灭
    // 1. 初始化 GPIO 并配置 LED
    IoTGpioInit(LED_GPIO);
    IoTGpioSetDir(LED_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(LED_GPIO, ledValue); // 初始关闭 LED
    // 2. 配置复用引脚 GPIO 5 作为模拟量输入（绝对不能配置内部上拉！）
    hi_io_set_func(HI_IO_NAME_GPIO_5, HI_IO_FUNC_GPIO_5_GPIO);
    hi_gpio_set_dir(HI_GPIO_IDX_5, HI_GPIO_DIR_IN);
    printf("ADC Key LED Control Task Started!\r\n");
    while (1)
    {
        // 读取并分析当前的 ADC 按键状态
        KeyEvent key = ReadKey();
        switch (key)
        {
            case KEY_EVENT_NONE:
                break;
            case KEY_EVENT_S1:
                ledValue = IOT_GPIO_VALUE0;
                break;
            case KEY_EVENT_S2:
                ledValue = IOT_GPIO_VALUE1;
                break;
            case KEY_EVENT_S3:
                ledValue = ledValue == IOT_GPIO_VALUE0 ? IOT_GPIO_VALUE1 : IOT_GPIO_VALUE0;
                break;
            default:
                break;
        }
        if (key != KEY_EVENT_NONE) {
            IoTGpioSetOutputVal(LED_GPIO, ledValue);
            printf("KEY_EVENT_S%d LED %s\r\n", (int)key, ledValue == IOT_GPIO_VALUE0 ? "ON" : "OFF");
        }
        osDelay(5);
    }
}
void key_demo(void)
{
    osThreadAttr_t attr = {0};
    attr.name = "KeyControlTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 4096;
    attr.priority = osPriorityNormal;
    // 创建并运行合并后的任务
    if (osThreadNew((osThreadFunc_t)my_gpio_adc_control_demo, NULL, &attr) == NULL) {
        printf("[key_demo] Failed to create KeyControlTask!\n");
    }
}
SYS_RUN(key_demo);
