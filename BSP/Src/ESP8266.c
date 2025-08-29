/* ESP8266.c */
#include "ESP8266.h"
#include <stdarg.h>

extern UART_HandleTypeDef huart1;
MQTT_Client mqtt_client = {
    .client_id = "STM32_Client",
    .username = MQTT_USERNAME,  // 初始化用户名
    .password = MQTT_PASSWORD,  // 初始化密码
    .keepalive = 60,
    .connected = 0
};

static char rx_buffer[RX_BUFFER_SIZE];
static uint16_t rx_index = 0;

/* 发送AT指令并等待响应 */
static ESP_Status SendATCommand(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    char cmd[256];  // 增大缓冲区以适应MQTT指令
    vsnprintf(cmd, sizeof(cmd), format, args);
    va_end(args);

    printf("[TX] %s\r\n", cmd);
    HAL_UART_Transmit(&huart1, (uint8_t*)cmd, strlen(cmd), 1000);
    HAL_UART_Transmit(&huart1, (uint8_t*)"\r\n", 2, 1000);

    return ESP_OK;
}

// /* 带超时的响应接收 */
// static ESP_Status WaitResponse(const char* expected, uint32_t timeout)
// {
//     uint32_t start = HAL_GetTick();
//     rx_index = 0;
//     memset(rx_buffer, 0, sizeof(rx_buffer));

//     while((HAL_GetTick() - start) < timeout) {
//         if(HAL_UART_Receive(&huart1, (uint8_t*)&rx_buffer[rx_index], 1, 10) == HAL_OK) {
//             if(rx_buffer[rx_index] == '\n' || rx_index >= RX_BUFFER_SIZE-1) {
//                 printf("[RX] %s", rx_buffer);
//                 if(strstr(rx_buffer, expected) != NULL) {
//                     return ESP_OK;
//                 }
//                 if(strstr(rx_buffer, "ERROR") != NULL) {
//                     return ESP_FAIL;
//                 }
//                 rx_index = 0;
//                 memset(rx_buffer, 0, sizeof(rx_buffer));
//             } else {
//                 rx_index++;
//             }
//         }
//     }
//     return ESP_FAIL;
// }
/* 增强版带超时的响应接收 - 支持多行响应和实时匹配 */
/* 增强版带超时的响应接收 - 解决回显问题 */
/* 完全重写的串口响应处理函数 */
static ESP_Status WaitResponse(const char* expected, uint32_t timeout)
{
    uint32_t start = HAL_GetTick();
    rx_index = 0;
    memset(rx_buffer, 0, sizeof(rx_buffer));
    
    printf("Waiting for: '%s' (timeout: %lums)\r\n", expected, timeout);

    while((HAL_GetTick() - start) < timeout) {
        uint8_t byte;
        HAL_StatusTypeDef uart_status = HAL_UART_Receive(&huart1, &byte, 1, 10);
        
        if(uart_status == HAL_OK) {
            // 存储接收到的字节
            if(rx_index < RX_BUFFER_SIZE - 1) {
                rx_buffer[rx_index++] = byte;
                rx_buffer[rx_index] = '\0'; // 保持字符串终止
            }
            
            // 调试输出：实时显示接收到的字符
            HAL_UART_Transmit(&huart1, &byte, 1, 10);
            
            // 检查是否收到预期响应
            if(strstr(rx_buffer, expected) != NULL) {
                printf("\r\n>> Found expected: '%s'\r\n", expected);
                return ESP_OK;
            }
            
            // 检查错误响应
            if(strstr(rx_buffer, "ERROR") != NULL || 
               strstr(rx_buffer, "FAIL") != NULL) {
                printf("\r\n>> Error detected!\r\n");
                return ESP_FAIL;
            }
            
            // 检查OK响应
            if(strstr(rx_buffer, "OK") != NULL) {
                printf("\r\n>> OK detected\r\n");
                return ESP_OK;
            }
            
            // 检查连接成功消息
            if(strstr(rx_buffer, "CONNECTED") != NULL) {
                printf("\r\n>> Connected detected\r\n");
            }
        }
        else if(uart_status == HAL_TIMEOUT) {
            // 没有数据时检查缓冲区
            if(rx_index > 0) {
                // 检查部分响应
                if(strstr(rx_buffer, expected) != NULL) {
                    printf("\r\n>> Found expected in partial: '%s'\r\n", expected);
                    return ESP_OK;
                }
                
                // 特殊处理：回车符单独出现的情况
                if(rx_index == 1 && rx_buffer[0] == '\r') {
                    // 可能是行结束符，重置缓冲区
                    rx_index = 0;
                    memset(rx_buffer, 0, sizeof(rx_buffer));
                }
            }
        }
    }
    
    // 超时处理
    printf("\r\n>> Timeout waiting for '%s'\r\n", expected);
    if(rx_index > 0) {
        printf(">> Received data: ");
        for(uint16_t i = 0; i < rx_index; i++) {
            if(rx_buffer[i] >= 32 && rx_buffer[i] <= 126) {
                printf("%c", rx_buffer[i]); // 打印可打印字符
            } else {
                printf("[0x%02X]", rx_buffer[i]); // 打印非打印字符的十六进制
            }
        }
        printf("\r\n");
    } else {
        printf(">> No data received\r\n");
    }
    
    return ESP_FAIL;
}
/* 改进的模块初始化 */
void ESP8266_Init(void)
{
    printf("\r\n======== ESP8266 Initialization ========\r\n");
    
    // 1. 硬件复位前确保串口稳定
    HAL_Delay(1000);
    
    // 2. 硬件复位
    printf("Sending hardware reset...\r\n");
    SendATCommand("AT+RST");
    
    // 3. 等待模块启动（延长等待时间）
    uint32_t start = HAL_GetTick();
    while((HAL_GetTick() - start) < 5000) {
        if(HAL_UART_Receive(&huart1, (uint8_t*)rx_buffer, RX_BUFFER_SIZE, 100) == HAL_OK) {
            // 检查就绪消息
            if(strstr(rx_buffer, "ready") != NULL) {
                printf("Module ready detected\r\n");
                break;
            }
        }
    }
    HAL_Delay(1000);
    
    // 4. 关闭命令回显（关键步骤）
    printf("Disabling command echo...\r\n");
    SendATCommand("ATE0");
    if(WaitResponse("OK", 2000) != ESP_OK) {
        printf("Warning: Failed to disable echo!\r\n");
    }
    
    // 5. 设置WiFi模式
    printf("Setting WiFi mode to STA...\r\n");
    SendATCommand("AT+CWMODE=1");
    if(WaitResponse("OK", 2000) != ESP_OK) {
        printf("Warning: Failed to set WiFi mode!\r\n");
    }

    // 6. 连接WiFi（带重试机制）
    printf("Connecting to WiFi: %s...\r\n", WIFI_SSID);
    for(int i = 0; i < 3; i++) {
        SendATCommand("AT+CWJAP=\"%s\",\"%s\"", WIFI_SSID, WIFI_PASS);
        if(WaitResponse("OK", 15000) == ESP_OK) {
            printf("WiFi Connected!\r\n");
            break;
        } else {
            printf("WiFi connection failed, retrying (%d/3)...\r\n", i+1);
            HAL_Delay(2000);
        }
    }

    // 7. 获取IP地址（简化处理）
    printf("Getting IP address...\r\n");
    SendATCommand("AT+CIFSR");
    WaitResponse("+CIFSR:", 3000);
    
    printf("======== Initialization Complete ========\r\n");
}

/* MQTT连接（使用AT指令集） */
ESP_Status MQTT_Connect(MQTT_Client* client)
{
    printf("Configuring MQTT client...\r\n");
    
    // 配置MQTT用户参数
    SendATCommand("AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"", 
                 client->client_id, client->username, client->password);
    if(WaitResponse("OK", 5000) != ESP_OK) {
        printf("MQTT config failed! Retrying...\r\n");
        // 重试一次
        SendATCommand("AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"", 
                     client->client_id, client->username, client->password);
        if(WaitResponse("OK", 5000) != ESP_OK) {
            printf("MQTT config failed after retry!\r\n");
            return ESP_FAIL;
        }
    }
    
    printf("Connecting to MQTT broker: %s:%d\r\n", MQTT_BROKER, MQTT_PORT);
    SendATCommand("AT+MQTTCONN=0,\"%s\",%d,1", MQTT_BROKER, MQTT_PORT);
    
    // 等待连接成功（增加超时时间）
    if(WaitResponse("OK", 10000) == ESP_OK && 
       WaitResponse("+MQTTCONNECTED", 10000) == ESP_OK) {
        client->connected = 1;
        printf("MQTT Connected!\r\n");
        return ESP_OK;
    }
    
    printf("MQTT connection failed!\r\n");
    return ESP_FAIL;
}

/* 发布消息（使用AT指令） */
void MQTT_Publish(const char* topic, const char* msg)
{
    if(!mqtt_client.connected) return;
    
    // AT+MQTTPUB=0,"主题","消息",QoS,retain
    SendATCommand("AT+MQTTPUB=0,\"%s\",\"%s\",1,0", topic, msg);
    if(WaitResponse("OK", 2000) == ESP_OK) {
        printf("Message published!\r\n");
    } else {
        printf("Publish failed!\r\n");
    }
}

/* 订阅主题（使用AT指令） */
void MQTT_Subscribe(const char* topic)
{
    if(!mqtt_client.connected) return;
    
    // AT+MQTTSUB=0,"主题",QoS
    SendATCommand("AT+MQTTSUB=0,\"%s\",1", topic);
    if(WaitResponse("OK", 2000) == ESP_OK) {
        printf("Subscribed to: %s\r\n", topic);
    } else {
        printf("Subscribe failed!\r\n");
    }
}

/* 断开MQTT连接（新增函数） */
void MQTT_Disconnect(void)
{
    if(!mqtt_client.connected) return;
    
    // AT+MQTTCLEAN=0 (LinkID=0)
    SendATCommand("AT+MQTTCLEAN=0");
    if(WaitResponse("OK", 2000) == ESP_OK) {
        mqtt_client.connected = 0;
        printf("MQTT Disconnected!\r\n");
    }
}