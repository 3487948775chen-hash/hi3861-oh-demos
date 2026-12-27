#include "../../../network.local.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmsis_os2.h"

#include "MQTTLiteOS.h"

#include "MQTTClient.h"

#include "lwip/netifapi.h"
#include "lwip/netif.h"

Network n;
MQTTClient mq_client;
static unsigned char outgoing[5120], incoming[5120];

static void messageArrived(MessageData *data)
{
    if (data && data->message)
        printf("MQTT received %lu bytes\n", (unsigned long)data->message->payloadlen);
}

int mqtt_connect(void)
{
    int rc = 0;

    /* 1. 初始化网络与连接服务器 */
    NetworkInit(&n);
    rc = NetworkConnect(&n, MQTT_BROKER_IP, MQTT_BROKER_PORT);
    if (rc != 0) return -1;
    MQTTClientInit(&mq_client, &n, 1000, outgoing, sizeof(outgoing), incoming, sizeof(incoming));

    MQTTPacket_connectData data = MQTTPacket_connectData_initializer;
    data.MQTTVersion = 3;
    data.keepAliveInterval = 30;
    data.cleansession = 1;
    data.clientID.cstring = MQTT_CLIENT_ID;
    data.username.cstring = MQTT_USERNAME;
    data.password.cstring = MQTT_PASSWORD;

    /* 连接并订阅后启动后台任务 */
    rc = MQTTConnect(&mq_client, &data);
    if (rc != 0) {
        printf("MQTTConnect failed, rc = %d\n", rc);
        return -1;
    }
    printf("MQTT Connected Successful!\n");

    rc = MQTTSubscribe(&mq_client, MQTT_TOPIC_SUB, QOS0, messageArrived);
    if (rc != 0) return rc;
    MQTTStartTask(&mq_client);

    MQTTMessage message = {0};
    char payload[] = "hello from Hi3861";
    message.qos = QOS0;
    message.payload = payload;
    message.payloadlen = strlen(payload);
    return MQTTPublish(&mq_client, MQTT_TOPIC_PUB_STATUS, &message);
}
