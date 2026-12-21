#ifndef H_PS2_H
#define H_PS2_H

// 引脚定义
#define PS2_DATA_PIN  GPIO_Pin_15  // 数据输入
#define PS2_CMD_PIN   GPIO_Pin_14  // 命令输出
#define PS2_CS_PIN    GPIO_Pin_13  // 片选
#define PS2_CLK_PIN   GPIO_Pin_12  // 时钟

// 引脚读写
#define PS2_RD()      GPIO_ReadInputDataBit(GPIOA, PS2_DATA_PIN)
#define PS2_WCMD(x)   GPIO_WriteBit(GPIOA, PS2_CMD_PIN, (BitAction)(x))
#define PS2_WCS(x)    GPIO_WriteBit(GPIOA, PS2_CS_PIN, (BitAction)(x))
#define PS2_WCLK(x)   GPIO_WriteBit(GPIOA, PS2_CLK_PIN, (BitAction)(x))

#define PS2_START_CMD  0x01  // 开始通信
#define PS2_READ_CMD   0x42  // 请求数据
#define PS2_DUMMY_BYTE 0xFF  // 占位字节

extern u8 PS2_Data[9];

void PS2_Init(void);
u8 PS2_SwapByte(u8 data);
void PS2_ReadData(void);

#endif
