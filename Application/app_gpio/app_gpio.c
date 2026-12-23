#include "main.h"

void APP_GPIO_Init(void)
{
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	rcc_init();
	SysTick_Init();
	SWJ_GPIO_Init();
	LED_Init();
	BEEP_Init();
	LED_OFF();
	BEEP_OFF();
	KEY_Init();
	APP_USART_Init();
	APP_Setup_start();
	SPI_FLASH_Init();
	Servo_Init();
	TIM2_Init(19999, 71);
	APP_SERVO_Init();
	Servo_Start();
	APP_PS2_Init();
	SPI_FLASH_ON(0);
}

void APP_LED_Run(void)
{
	static u32 time_count = 0;

	if (millis() - time_count < 1000)
	{
		return;
	}

	time_count = millis();
	LED_TOGGLE();
}

void APP_Setup_start(void)
{
	u8 i;
	for (i = 0; i < 3; i++)
	{
		BEEP_ON();
		LED_ON();
		Delay_ms(100);
		BEEP_OFF();
		LED_OFF();
		Delay_ms(100);
	}
}

void APP_KEY_Run(void)
{
	KEY_Event KEY1_Event = KEY1_GetEvent();
	KEY_Event KEY2_Event = KEY2_GetEvent();
	if (KEY1_Event == KEY_SHORT)
	{
		APP_Setup_start();
		SPI_FLASH_ON(1);
		//u8 a, b;
		//a = 0;
		//b = 0;
		//a = SPI_FLASH_ReadByte(0);
		//a++;
		//b++;
		//USART_Printf(USART_DEBUG, "a=%d,b=%d\r\n", a, b);
		SPI_FLASH_EraseSector(0);
		//SPI_FLASH_WriteByte(0, a);
	}
	else if (KEY1_Event == KEY_ELONG)
	{
		LED_ON();
	}

	if (KEY2_Event == KEY_SHORT)
	{
		APP_Setup_start();
		SPI_FLASH_ON(0);
	}
	else if (KEY2_Event == KEY_ELONG)
	{
		LED_ON();
	}
}
