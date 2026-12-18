#ifndef H_TIMER_
#define H_TIMER_H

// 系统滴答定时器
void SysTick_Init(void);
u32 millis(void);

// TIM2
void TIM2_Init(u16 arr, u16 psc);
void Servo_Start(void);

#endif
