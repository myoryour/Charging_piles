#ifndef _LED_H_
#define _LED_H_


#include "main.h"


#define LED_ON     HAL_GPIO_WritePin(GPIOA, LED2_Pin|LED3_Pin, GPIO_PIN_RESET)					//亮起LED灯
#define LED_OFF    HAL_GPIO_WritePin(GPIOA, LED2_Pin|LED3_Pin, GPIO_PIN_SET)					  //熄灭LED灯
#define LED_Toggle  HAL_GPIO_TogglePin(GPIOA,LED2_Pin|LED3_Pin)                                     //LED灯的状态翻转


void LED_Breathe(void const * argument);

#endif