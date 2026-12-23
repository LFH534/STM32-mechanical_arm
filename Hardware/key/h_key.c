#include "main.h"

static u32 KEY1_DebounceTime = 0; // 消抖时间
static u32 KEY1_PressTime = 0;	  // 按下时间

static u32 KEY2_DebounceTime = 0; // 消抖时间
static u32 KEY2_PressTime = 0;	  // 按下时间

static KEY_STATE KEY1_State = KEY_IDLE;
static KEY_STATE KEY2_State = KEY_IDLE;
static KEY_Event KEY1_Event = KEY_NONE;
static KEY_Event KEY2_Event = KEY_NONE;

/// @brief 按键初始化
/// @param  无
void KEY_Init(void)
{
	RCC_APB2PeriphClockCmd(KEY_GPIO_CLK, ENABLE);
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Pin = KEY1_GPIO_Pin | KEY2_GPIO_Pin;
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(KEY_GPIO_PORT, &GPIO_InitStruct);
}

/**
 * @brief 按键扫描
 *
 */
void KEY_Scan(void)
{
	switch (KEY1_State)
	{
	case KEY_IDLE:	//空闲状态
		if (KEY1_Get() == 0)
		{
			KEY1_State = KEY_DEBOUNCE;	//按下消抖
		}
		break;
	case KEY_DEBOUNCE:	//按下消抖
		if (KEY1_Get() == 0)
		{
			KEY1_DebounceTime++;
			if (KEY1_DebounceTime >= DITHER_TIME)
			{
				KEY1_State = KEY_PRESSED;
				KEY1_DebounceTime = 0;
			}
		}
		else
		{
			KEY1_DebounceTime = 0;
			KEY1_State = KEY_IDLE;
		}
		break;

	case KEY_PRESSED:
		if (KEY1_Get() == 0)
		{
			KEY1_PressTime++;
			if (KEY1_PressTime >= LONG_PRESS_TIME)
			{
				KEY1_State = KEY_SLONG;
				KEY1_Event = KEY_ELONG;
			}
		}
		else
		{
			KEY1_State = KEY_RELEASE;
		}
		break;

	case KEY_RELEASE:
		if (KEY1_Get() == 1)
		{
			KEY1_DebounceTime++;
			if (KEY1_DebounceTime >= DITHER_TIME)
			{
				if (KEY1_PressTime < LONG_PRESS_TIME)
				{
					KEY1_Event = KEY_SHORT;
				}
				KEY1_PressTime = 0;
				KEY1_DebounceTime = 0;
				KEY1_State = KEY_IDLE;
			}
		}
		else
		{
			KEY1_DebounceTime = 0;
			if (KEY1_PressTime >= LONG_PRESS_TIME)
			{
				KEY1_State = KEY_SLONG;
			}
			else
			{
				KEY1_State = KEY_PRESSED;
			}
		}

		break;
	case KEY_SLONG:
		if (KEY1_Get() == 0)
		{
			KEY1_Event = KEY_ELONG;
		}
		
		if (KEY1_Get() == 1)
		{
			KEY1_State = KEY_RELEASE;
		}
		break;
	default:
		break;
	}

	switch (KEY2_State)
	{
	case KEY_IDLE:
		if (KEY2_Get() == 0)
		{
			KEY2_State = KEY_DEBOUNCE;
		}
		break;
	case KEY_DEBOUNCE:
		if (KEY2_Get() == 0)
		{
			KEY2_DebounceTime++;
			if (KEY2_DebounceTime >= DITHER_TIME)
			{
				KEY2_State = KEY_PRESSED;
				KEY2_DebounceTime = 0;
			}
		}
		else
		{
			KEY2_DebounceTime = 0;
			KEY2_State = KEY_IDLE;
		}
		break;

	case KEY_PRESSED:
		if (KEY2_Get() == 0)
		{
			KEY2_PressTime++;
			if (KEY2_PressTime >= LONG_PRESS_TIME)
			{
				KEY2_State = KEY_SLONG;
				KEY2_Event = KEY_ELONG;
			}
		}
		else
		{
			KEY2_State = KEY_RELEASE;
		}
		break;

	case KEY_RELEASE:
		if (KEY2_Get() == 1)
		{
			KEY2_DebounceTime++;
			if (KEY2_DebounceTime >= DITHER_TIME)
			{
				if (KEY2_PressTime < LONG_PRESS_TIME)
				{
					KEY2_Event = KEY_SHORT;
				}
				KEY2_PressTime = 0;
				KEY2_DebounceTime = 0;
				KEY2_State = KEY_IDLE;
			}
		}
		else
		{
			KEY2_DebounceTime = 0;
			if (KEY2_PressTime >= LONG_PRESS_TIME)
			{
				KEY2_State = KEY_SLONG;
			}
			else
			{
				KEY2_State = KEY_PRESSED;
			}
		}

		break;
	case KEY_SLONG:
		if (KEY2_Get() == 0)
		{
			KEY2_Event = KEY_ELONG;
		}
		
		if (KEY2_Get() == 1)
		{
			KEY2_State = KEY_RELEASE;
		}
		break;
	default:
		break;
	}


}

KEY_Event KEY1_GetEvent(void)
{
	KEY_Event event = KEY1_Event;
	KEY1_Event = KEY_NONE;
	return event;
}

KEY_Event KEY2_GetEvent(void)
{
	KEY_Event event = KEY2_Event;
	KEY2_Event = KEY_NONE;
	return event;
}
