#include "LED.h"
#include "cmsis_os.h"        // CMSIS-RTOS API（FreeRTOS集成）

void LED_Breathe(void const * argument)
{
    LED_ON;
    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(500));
        LED_Toggle;
    }
}
