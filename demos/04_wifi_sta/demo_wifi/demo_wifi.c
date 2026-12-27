#include "../../../network.local.h"
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "ohos_init.h"
#include "cmsis_os2.h"

// 引入海思官方 Wi-Fi 核心接口
#include <hi_wifi_api.h>

void app_demo_wifi(void)
{
    int ret;
    char ifname[64] = {0};
    int len = sizeof(ifname);

    printf("[WiFi_Demo] ========= Start WiFi Experiment =========\n");

    // (1) 开启 STA 模式
    ret = hi_wifi_sta_start(ifname, &len);
    if (ret != 0) {
        printf("[WiFi_Demo] hi_wifi_sta_start failed, error = %d\n", ret);
        return;
    }
    printf("[WiFi_Demo] (1) STA Mode started on interface: %s\n", ifname);

    // (3) 扫描附近的热点
    ret = hi_wifi_sta_scan();
    if (ret != 0) {
        printf("[WiFi_Demo] hi_wifi_sta_scan failed\n");
    }
    printf("[WiFi_Demo] (2) Scan command sent, waiting 2s...\n");
    sleep(2);

    hi_wifi_assoc_request req = {0};
    if (!WIFI_SSID[0] || !WIFI_PASSWORD[0] ||
        sizeof(WIFI_SSID) > sizeof(req.ssid) ||
        sizeof(WIFI_PASSWORD) > sizeof(req.key)) {
        printf("Check network.local.h\n");
        return;
    }
    memcpy(req.ssid, WIFI_SSID, sizeof(WIFI_SSID));
    memcpy(req.key, WIFI_PASSWORD, sizeof(WIFI_PASSWORD));
    req.auth = HI_WIFI_SECURITY_WPA2PSK;

    // (4) 连接热点
    ret = hi_wifi_sta_connect(&req);
    if (ret != 0) {
        printf("[WiFi_Demo] hi_wifi_sta_connect failed, error = %d\n", ret);
        return;
    }

    printf("STA connection requested; verify association separately.\n");
}

// 包装 CMSIS 任务线程
void WiFi_Task(void *arg)
{
    (void)arg;
    app_demo_wifi();

    while(1) {
        usleep(1000000);
    }
}

// 入口注册
void wifi_demo_entry(void)
{
    osThreadAttr_t attr = {0};
    attr.name = "WiFi_Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 4096;
    attr.priority = 24;

    if (osThreadNew((osThreadFunc_t)WiFi_Task, NULL, &attr) == NULL) {
        printf("[WiFi_Demo] Failed to create WiFi_Task!\n");
    }
}

SYS_RUN(wifi_demo_entry);
