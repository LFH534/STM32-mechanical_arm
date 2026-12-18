#ifndef APP_USART_H
#define APP_USART_H
#include "main.h"                  // Device header

void APP_USART_Init(void);
void APP_USART_Run(void);
void Parse_cmd(u8 *cmd);

#endif
