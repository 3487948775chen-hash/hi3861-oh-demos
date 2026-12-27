#include "../../../network.local.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "hi_wifi_api.h"
#include "mqtt_test.h" // 引入你的头文件

#include "lwip/netifapi.h"
#include "lwip/netif.h" // 【新增这一行】专门用来定义 struct netif 结构体

/// 初始化 Wi-Fi 并连接
int hi_wifi_start_connect(void)
{
    int ret;
    hi_wifi_assoc_request assoc_req = {0};

    /* 0. 开启 STA 模式 (已修正函数名和参数) */
    char ifname[16] = {0}; // 用来存放网卡名字的缓冲区
    int len = sizeof(ifname);
    ret = hi_wifi_sta_start(ifname, &len);
    if (ret != 0) { // 0 代表成功 (HISI_OK)
        printf("[WIFI] Start STA failed! ret=%d\n", ret);
        return -1;
    }

    if (!WIFI_SSID[0] || !WIFI_PASSWORD[0] || !MQTT_BROKER_IP[0] ||
        sizeof(WIFI_SSID) > sizeof(assoc_req.ssid) ||
        sizeof(WIFI_PASSWORD) > sizeof(assoc_req.key)) return -1;
    memcpy(assoc_req.ssid, WIFI_SSID, sizeof(WIFI_SSID));
    assoc_req.auth = HI_WIFI_SECURITY_WPA2PSK;
    memcpy(assoc_req.key, WIFI_PASSWORD, sizeof(WIFI_PASSWORD));

    /* 4. 发起连接 */
    ret = hi_wifi_sta_connect(&assoc_req);
    if (ret != 0) {
        printf("[WIFI] Connect failed! ret=%d\n", ret);
        return -1;
    }
    printf("[WIFI] Connect Success!\n");
    return 0;
}
// 主任务入口

static void MqttMainTask(void *arg)
{
    (void)arg;

    // 1. 先连接 WiFi
    if (hi_wifi_start_connect() == 0) {
        printf("[WIFI] Connected to AP! Starting DHCP...\n");

        // 等待地址就绪后再连接 Broker。
        struct netif *netif = netifapi_netif_find("wlan0"); // 找到无线网卡
        if (!netif || netifapi_dhcp_start(netif) != 0) return;
        for (unsigned retry = 0; retry < 100; ++retry) {
            if (!ip4_addr_isany(&netif->ip_addr.u_addr.ip4)) break;
            osDelay(100);
        }
        if (ip4_addr_isany(&netif->ip_addr.u_addr.ip4)) {
            printf("DHCP timeout\n");
            return;
        }
        mqtt_connect();
    }
}

// 注册入口函数
static void MqttTestEntry(void)
{
    osThreadAttr_t attr = {0};
    attr.name = "MqttMainTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 4096; // 分配足够的栈空间
    attr.priority = osPriorityNormal;

    if (osThreadNew(MqttMainTask, NULL, &attr) == NULL) {
        printf("[MQTT] Failed to create MqttMainTask!\n");
    }
}

SYS_RUN(MqttTestEntry);
