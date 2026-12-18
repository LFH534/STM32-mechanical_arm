#include "main.h"

// 舵机数据结构体
Servo_t Servo[SERVO_NUM];

/**
 * @brief 初始化GPIO和参数
 */
void Servo_Init(void)
{
    RCC_APB2PeriphClockCmd(SERVO_GPIO_CLK, ENABLE);

    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStruct.GPIO_Pin = SERVO0_Pin | SERVO1_Pin |SERVO2_Pin | SERVO3_Pin |SERVO4_Pin | SERVO5_Pin;
    GPIO_Init(SERVO_GPIO, &GPIO_InitStruct);

    GPIO_WriteBit(SERVO_GPIO,SERVO0_Pin | SERVO1_Pin | SERVO2_Pin |SERVO3_Pin | SERVO4_Pin | SERVO5_Pin,Bit_RESET);

    for (u8 i = 0; i < SERVO_NUM; i++)
    {
        Servo[i].target = 1500;
        Servo[i].current = 1500;
        Servo[i].duration = 0;
        Servo[i].step = 0;
    }
}

/**
 * @brief 设置指定舵机 GPIO 电平
 */
void Servo_PinSet(u8 index, BitAction level)
{
    switch (index)
    {
    case 0:
        GPIO_WriteBit(SERVO_GPIO, SERVO0_Pin, level);
        break;
    case 1:
        GPIO_WriteBit(SERVO_GPIO, SERVO1_Pin, level);
        break;
    case 2:
        GPIO_WriteBit(SERVO_GPIO, SERVO2_Pin, level);
        break;
    case 3:
        GPIO_WriteBit(SERVO_GPIO, SERVO3_Pin, level);
        break;
    case 4:
        GPIO_WriteBit(SERVO_GPIO, SERVO4_Pin, level);
        break;
    case 5:
        GPIO_WriteBit(SERVO_GPIO, SERVO5_Pin, level);
        break;
    default:
        break;
    }
}

/**
 * @brief 计算浮点数绝对值
 */
static float Servo_Abs(float value)
{
    return (value >= 0) ? value : -value;
}

/**
 * @brief 设置舵机目标脉宽和运动时间
 */
void Servo_MoveTo(uint8_t index, uint16_t target, uint16_t duration)
{
    if (index >= SERVO_NUM)
    {
        return;
    }

    // target 为 0 时停止当前运动
    if (target == 0)
    {
        Servo[index].target = (uint16_t)Servo[index].current;
        Servo[index].duration = 0;
        Servo[index].step = 0;
        return;
    }

    // 限制目标脉宽
    if (target > 2490)
    {
        target = 2490;
    }
    else if (target < 510)
    {
        target = 510;
    }

    Servo[index].target = target;
    Servo[index].duration = duration;

    // 执行时间不足一次更新周期，直接到达目标
    if (duration < SERVO_UPDATE_MS)
    {
        Servo[index].current = target;
        Servo[index].duration = 0;
        Servo[index].step = 0;
        return;
    }

    // 计算更新次数(向上取整)和每次变化量
    u16 updates = (duration + SERVO_UPDATE_MS - 1) / SERVO_UPDATE_MS;
    Servo[index].step = ((float)target - Servo[index].current) / updates;
}

/**
 * @brief 更新舵机当前位置
 */
void Servo_Update(u8 index)
{
    float difference = Servo[index].target - Servo[index].current;

    if (Servo_Abs(difference) <= Servo_Abs(Servo[index].step))
    {
        Servo[index].current = Servo[index].target;
        Servo[index].step = 0;
    }
    else
    {
        Servo[index].current += Servo[index].step;
    }
}
