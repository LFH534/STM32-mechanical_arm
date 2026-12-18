#include "main.h"                  

void Delay_ns(u32 xns)
{
	while(xns--);
	return;
}
void Delay_us(u32 xus)
{
	uint32_t i;
	
	while(xus--)
	{
		i=10;
		while(i--);
	}
}

void Delay_ms(u32 xms)
{
	u32 systick_temp = millis();
	while(xms>(millis()-systick_temp))
	{
		if(systick_temp>millis())	// 无符号时间差在计数器回绕时仍然有效
		{
			//xms = xms-(0xffffffff-systick_temp);
			//systick_temp = 0;
		}
	}
}

void Delay_s(u32 xs)
{
	while(xs--)
	{
		Delay_ms(1000);
	}
}
