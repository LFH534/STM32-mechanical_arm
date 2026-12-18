#ifndef H_BEEP_H
#define H_BEEP_H


#define BEEP_PIN GPIO_Pin_5
#define BEEP_GPIO_PORT GPIOB
#define BEEP_GPIO_CLK RCC_APB2Periph_GPIOB

//控制
#define BEEP_GET_LEVEL() GPIO_ReadOutputDataBit(BEEP_GPIO_PORT,BEEP_PIN)
#define BEEP_ON() GPIO_SetBits(BEEP_GPIO_PORT,BEEP_PIN)
#define BEEP_OFF() GPIO_ResetBits(BEEP_GPIO_PORT,BEEP_PIN)
#define BEEP_TOGGLE() GPIO_WriteBit(BEEP_GPIO_PORT,BEEP_PIN,(BitAction)(!(BEEP_GET_LEVEL())))


void BEEP_Init(void);
void BEEP_ON_Times(u32 times,u32 delay);
	

#endif
