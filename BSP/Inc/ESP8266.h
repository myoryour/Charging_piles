/* ESP8266.h */
#ifndef ESP8266_H
#define ESP8266_H

#include "main.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// 网络配置
#define WIFI_SSID      "TT"
#define WIFI_PASS      "12345678"
#define MQTT_BROKER    "192.168.175.120"
#define MQTT_USERNAME  "WINDOW11"   // 新增用户名
#define MQTT_PASSWORD  "123456"     // 新增密码
#define MQTT_PORT      1883
#define MAX_RETRIES    3
#define RX_BUFFER_SIZE 512

typedef enum {
    ESP_OK = 0,
    ESP_FAIL = -1
} ESP_Status;

typedef struct {
    uint8_t connected;
    uint16_t keepalive;
    char client_id[32];
    char username[32];  // 新增用户名字段
    char password[32];  // 新增密码字段
} MQTT_Client;

extern MQTT_Client mqtt_client;

// 公共接口
void ESP8266_Init(void);
ESP_Status MQTT_Connect(MQTT_Client* client);  // 更新函数声明
void MQTT_Publish(const char* topic, const char* msg);
void MQTT_Subscribe(const char* topic);
void MQTT_Disconnect(void);  // 新增断开连接函数

#endif /* ESP8266_H */