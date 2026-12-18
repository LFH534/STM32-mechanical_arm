#ifndef H_LED_H
#define H_LED_H

//LED引脚
#define LED_GPIO_Pin GPIO_Pin_13
#define LED_GPIO_PORT GPIOB
#define LED_GPIO_CLK RCC_APB2Periph_GPIOB

//控制
#define LED_GET_LEVEL() GPIO_ReadOutputDataBit(LED_GPIO_PORT,LED_GPIO_Pin)
#define LED_ON() GPIO_ResetBits(LED_GPIO_PORT,LED_GPIO_Pin)
#define LED_OFF() GPIO_SetBits(LED_GPIO_PORT,LED_GPIO_Pin)
#define LED_TOGGLE() GPIO_WriteBit(LED_GPIO_PORT,LED_GPIO_Pin,(BitAction)(!(LED_GET_LEVEL())))


void LED_Init(void);

#endif
