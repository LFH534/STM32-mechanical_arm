#ifndef __MAIN_H
#define __MAIN_H

//标准库文件
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>

//系统文件
#include "stm32f10x_conf.h"
#include "stm32f10x.h" // Device header
#include "h_rcc.h"
#include "h_timer.h"
#include "h_delay.h"
#include "h_led.h"
#include "app_gpio.h"
#include "h_beep.h"
#include "h_key.h"
#include "h_usart.h"
#include "app_usart.h"
#include "h_flash.h"
#include "h_servo.h"
#include "app_servo.h"
#include "h_ps2.h"
#include "app_ps2.h"


//初始化配置
void SWJ_GPIO_Init(void);   //SWJ引脚配置

#endif

