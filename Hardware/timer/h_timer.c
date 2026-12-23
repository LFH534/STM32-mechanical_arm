#include "main.h"
#include "h_servo.h"

// 舵机参数
#define SERVO_SLOT_US       2500

#define SERVO_PHASE_HIGH    0
#define SERVO_PHASE_LOW     1

// 舵机状态
static volatile u16 servo_pulse;    //脉宽
static volatile u8 servo_index; //舵机编号
static volatile u8 servo_phase; //本次输出脉宽

// SysTick 毫秒计数
static volatile u32 systick_ms = 0;

/**
 * @brief 初始化 SysTick，1ms 进入一次中断
 */
void SysTick_Init(void)
{
    SysTick_Config(SystemCoreClock / 1000);
}

/**
 * @brief SysTick 中断
 */
void SysTick_Handler(void)
{
    systick_ms++;

    static u8 key_scan_time = 0;

    key_scan_time++;
    if (key_scan_time >= 10)
    {
        KEY_Scan();
        key_scan_time = 0;
    }
}

/**
 * @brief 获取系统运行时间
 */
u32 millis(void)
{
    return systick_ms;
}


/**
 * @brief 初始化 TIM2
 * @param arr 自动重装载值
 * @param psc 预分频值
 *
 * 只配置定时器并不启动
 */
void TIM2_Init(u16 arr, u16 psc)
{
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    TIM_TimeBaseInitTypeDef TIM_InitStruct;

    TIM_InitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_InitStruct.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_InitStruct.TIM_Period = arr;
    TIM_InitStruct.TIM_Prescaler = psc;
    TIM_InitStruct.TIM_RepetitionCounter = 0;

    TIM_TimeBaseInit(TIM2, &TIM_InitStruct);

    // 关闭外设预加载寄存器,中断中需要动态修改ARR
    TIM_ARRPreloadConfig(TIM2, DISABLE);

    // 开启更新中断
    TIM_ClearITPendingBit(TIM2, TIM_IT_Update); 
    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);

    NVIC_InitTypeDef NVIC_InitStruct;

    NVIC_InitStruct.NVIC_IRQChannel = TIM2_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 2;

    NVIC_Init(&NVIC_InitStruct);
}


/**
 * @brief 启动舵机轮询调度
 */
void Servo_Start(void)
{
    servo_index = 0;
    servo_phase = SERVO_PHASE_LOW;

    // 第一轮先输出 DJ0 高电平
    servo_pulse = (u16)Servo[servo_index].current;

    TIM2->CNT = 0;
    TIM2->ARR = servo_pulse - 1;

    Servo_PinSet(servo_index, Bit_SET);

    TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    TIM_Cmd(TIM2, ENABLE);
}


/**
 * @brief TIM2 更新中断
 */
void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) != SET)
    {
        return;
    }
    
    TIM_ClearITPendingBit(TIM2, TIM_IT_Update);

    // 当前舵机已经完成一轮，切换回第一路
    if (servo_index >= SERVO_NUM)
    {
        servo_index = 0;
    }
    
    if (servo_phase == SERVO_PHASE_HIGH)
    {
        //读取当前舵机脉宽
        servo_pulse = (u16)Servo[servo_index].current;
        // 设置高电平持续时间
        TIM2->ARR = servo_pulse - 1;
        //输出高电平
        Servo_PinSet(servo_index, Bit_SET);
        //更新舵机运动位置
        Servo_Update(servo_index);
        //下一次处理中断输出低电平
        servo_phase = SERVO_PHASE_LOW;
    }
    else
    {
        //设置低电平持续时间
        TIM2->ARR = SERVO_SLOT_US - servo_pulse - 1;
        //输出低电平
        Servo_PinSet(servo_index, Bit_RESET);
        //切换下一路舵机
        servo_index++;
        // 下一次处理中断输出高电平
        servo_phase = SERVO_PHASE_HIGH;
    }
}
