#include "stm32f10x.h"

void rcc_init(void)
{
    //ErrorStatus HSEStartUpStatus;   //定义状态变量

    RCC_DeInit(); //重置RCC时钟配置为默认重置状态
    RCC_HSEConfig(RCC_HSE_ON);      //开启外部高速时钟
    //HSEStartUpStatus = ; //HSE启动状态

    while(RCC_WaitForHSEStartUp() == ERROR);   //等待外部时钟启动完成

    //设置内部总线时钟
    RCC_HCLKConfig(RCC_SYSCLK_Div1);    //AHB
    RCC_PCLK1Config(RCC_HCLK_Div2);   //APB1 36MHz
    RCC_PCLK2Config(RCC_HCLK_Div1);  //APB2 72MHz

    //配置PLL锁相环
    RCC_PLLConfig(RCC_PLLSource_HSE_Div1,RCC_PLLMul_9); //外部时钟源8MHz 9倍频 72MHz
	//开启锁相环
    RCC_PLLCmd(ENABLE);	

    while(RCC_GetFlagStatus(RCC_FLAG_PLLRDY)==RESET); //等待锁相环就绪
	RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);	//选择锁相环配置系统时钟
	
	while(RCC_GetSYSCLKSource()!=0x08);	//判断是否切换为锁相环作为系统时钟
	
	return;
	
}
