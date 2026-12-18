#ifndef H_KEY_H
#define H_KEY_H

//扫描时间,每10ms进一次中断
#define KEY_50MS 5
#define KEY_100MS 10
#define KEY_200MS 20
#define KEY_500MS 50
#define KEY_1S 100
#define KEY_2S 200
#define KEY_3S 300

//消抖时间
#define DITHER_TIME KEY_50MS
//长按时间
#define LONG_PRESS_TIME KEY_2S

//KEY引脚
#define KEY1_GPIO_Pin GPIO_Pin_8
#define KEY2_GPIO_Pin GPIO_Pin_11
#define KEY_GPIO_PORT GPIOA
#define KEY_GPIO_CLK RCC_APB2Periph_GPIOA 

// #define KEY1_GPIO_Pin GPIO_Pin_8
// #define KEY2_GPIO_Pin GPIO_Pin_10
// #define KEY_GPIO_PORT GPIOA
// #define KEY_GPIO_CLK RCC_APB2Periph_GPIOA

//按键控制
#define KEY1_Get() GPIO_ReadInputDataBit(KEY_GPIO_PORT,KEY1_GPIO_Pin)
#define KEY2_Get() GPIO_ReadInputDataBit(KEY_GPIO_PORT,KEY2_GPIO_Pin)
//extern u32 KEY1_Press_time,KEY2_Press_time;


typedef enum
{
	KEY_IDLE,	  // 空闲
	KEY_DEBOUNCE, // 按下消抖
	KEY_PRESSED,  // 确认按下
	KEY_RELEASE,	  // 释放消抖
	KEY_SLONG	//长按状态
} KEY_STATE;

/// @brief 按键事件
typedef enum 
{
    KEY_NONE,   //未按下
    KEY_SHORT,  //短按
    KEY_ELONG,   //长按
}KEY_Event;


void KEY_Init(void);
void KEY_Scan(void);
KEY_Event KEY1_GetEvent(void);
KEY_Event KEY2_GetEvent(void);

#endif

