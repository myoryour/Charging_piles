#include "printf.h"
#include "cmsis_os.h"        // CMSIS-RTOS API（FreeRTOS集成）
#include <stdio.h>

extern UART_HandleTypeDef huart2;

void printf_test(void const * argment)
{
    while(1)
    {
        // char test_msg[] = "UART Test\r\n";
        // HAL_UART_Transmit(&huart2, (uint8_t*)test_msg, sizeof(test_msg)-1, 1000);
        vTaskDelay(pdMS_TO_TICKS(1000));
        printf("hello world \r\n");
    }
}



// 重定向printf到USART2
int __io_putchar(int ch) {
    HAL_UART_Transmit(&huart2, (uint8_t*)&ch, 1, HAL_MAX_DELAY);
    return ch;
  }
  
  // 对于某些编译器可能需要实现_write
  int _write(int fd, char* ptr, int len) {
    (void)fd;
    HAL_UART_Transmit(&huart2, (uint8_t*)ptr, len, HAL_MAX_DELAY);
    return len;
  }
