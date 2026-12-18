#include "main.h"

void SWJ_GPIO_Init(void)
{
	// 开启GPIOA,GPIOB,AFIO时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);

	// 释放舵机用的 PB3、PB4，保留 SWD 调试。
	GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);
}

int main()
{
	APP_GPIO_Init();
	u16 ID = SPI_FLASH_ReadID();
	USART_Printf(USART_DEBUG, "ID:%#X\r\n", ID);

	while (1)
	{
		APP_LED_Run();
		APP_KEY_Run();
		APP_USART_Run();
		Loop_action();
	}
}
