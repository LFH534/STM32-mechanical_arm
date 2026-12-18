#ifndef APP_GPIO_H
#define APP_GPIO_H
#include "stm32f10x.h"                  // Device header

void APP_GPIO_Init(void);
void APP_LED_Run(void);
void APP_Setup_start(void);
void APP_KEY_Run(void);

#endif
