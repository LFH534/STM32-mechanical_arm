
#ifndef H_SERVO_H
#define H_SERVO_H

// GPIO 配置
#define SERVO_GPIO GPIOB
#define SERVO_GPIO_CLK RCC_APB2Periph_GPIOB

// GPIO 引脚
#define SERVO0_Pin GPIO_Pin_3
#define SERVO1_Pin GPIO_Pin_8
#define SERVO2_Pin GPIO_Pin_9
#define SERVO3_Pin GPIO_Pin_6
#define SERVO4_Pin GPIO_Pin_7
#define SERVO5_Pin GPIO_Pin_4

// 舵机参数
#define SERVO_NUM 8
#define SERVO_UPDATE_MS 20

// 舵机运动数据
typedef struct
{
    uint16_t target;   // 目标脉宽
    float current;     // 当前脉宽
    uint16_t duration; // 执行时间
    float step;        // 每次变化量
} Servo_t;

// 舵机数据
extern Servo_t Servo[SERVO_NUM];

// 舵机控制接口
void Servo_Init(void);
void Servo_PinSet(u8 index, BitAction level);
void Servo_MoveTo(uint8_t index, uint16_t target, uint16_t duration);
void Servo_Update(u8 index);

#endif
