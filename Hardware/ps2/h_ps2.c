#include "main.h"

void PS2_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
    GPIO_SetBits(GPIOA,PS2_CMD_PIN | PS2_CS_PIN | PS2_CLK_PIN);
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Pin = PS2_CMD_PIN | PS2_CS_PIN | PS2_CLK_PIN;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA,&GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStruct.GPIO_Pin = PS2_DATA_PIN;
    GPIO_Init(GPIOA,&GPIO_InitStruct);

}

u8 PS2_SwapByte(u8 data)
{
    u8 Recv_data = 0;
    for (int i = 0; i < 8; i++)
    {
        PS2_WCMD((data>>i) & 0x01);
        Delay_us(6);
        PS2_WCLK(0);
        Delay_us(6);
        PS2_WCLK(1);
        Recv_data |= PS2_RD()<<i;
    }
    return Recv_data;
}

u8 PS2_Data[9] = {0};

void PS2_ReadData(void)
{
    PS2_WCS(0);
    PS2_Data[0] = PS2_SwapByte(PS2_START_CMD);
    PS2_Data[1] = PS2_SwapByte(PS2_READ_CMD);

    for (int i = 2; i < 9; i++)
    {
        PS2_Data[i] = PS2_SwapByte(PS2_DUMMY_BYTE);
    }
    PS2_WCS(1);
}
