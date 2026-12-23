#include "main.h"

void BEEP_Init(void)
{
	RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK,ENABLE);
		
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStruct.GPIO_Pin = BEEP_PIN;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	
	GPIO_Init(BEEP_GPIO_PORT,&GPIO_InitStruct);
}


/**
 * @brief 蜂鸣器开
 * 
 * @param times 几次
 * @param delay 多久
 */
void BEEP_ON_Times(u32 times,u32 delay)
{
	int i;
	for(i = 0;i<times;i++)
	{
		BEEP_ON();
		Delay_ms(delay);
		BEEP_OFF();
		Delay_ms(delay);
	}
}
