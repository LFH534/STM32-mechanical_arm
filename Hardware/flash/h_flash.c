#include "main.h"

static GPIO_InitTypeDef GPIO_InitStruct;
static SPI_InitTypeDef SPI_InitStruct;
static u8 SectorBuf[SECTORSIZE]; // 扇区临时缓冲区

/**
 * @brief LED引脚和SPI引脚重合,切换SPI和LED引脚状态
 *
 * @param x 1开 0关
 * @return
 */
void SPI_FLASH_ON(u8 x)
{
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_13;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	if (x) // 打开SPI
	{
		GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP; // 复用推挽
		GPIO_Init(GPIOB, &GPIO_InitStruct);
		GPIO_SetBits(GPIOB, GPIO_Pin_13);
		SPI_Cmd(SPI2, ENABLE);
	}
	else
	{
		SPI_Cmd(SPI2, DISABLE);
		GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP; // 普通推挽
		GPIO_Init(GPIOB, &GPIO_InitStruct);
	}
}

/**
 * @brief flash初始化
 *
 */
void SPI_FLASH_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE);

	GPIO_SetBits(GPIOB, GPIO_Pin_12 | GPIO_Pin_13); // 默认电平
	// 引脚初始化

	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP; // 普通推挽
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_12;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStruct);

	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP; // 复用推挽
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_13 | GPIO_Pin_15;
	GPIO_Init(GPIOB, &GPIO_InitStruct);

	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING; // 浮空输入
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_14;
	GPIO_Init(GPIOB, &GPIO_InitStruct);

	// SPI初始化
	SPI_InitStruct.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_256; // 波特率预分频
	SPI_InitStruct.SPI_CPHA = SPI_CPHA_2Edge;						  // 第二个时钟边沿采样
	SPI_InitStruct.SPI_CPOL = SPI_CPOL_High;						  // 时钟空闲时为高电平
	SPI_InitStruct.SPI_CRCPolynomial = 7;
	SPI_InitStruct.SPI_DataSize = SPI_DataSize_8b;
	SPI_InitStruct.SPI_Direction = SPI_Direction_2Lines_FullDuplex; // 双向双线全双工
	SPI_InitStruct.SPI_FirstBit = SPI_FirstBit_MSB;					// 数据位从高位开始传输
	SPI_InitStruct.SPI_Mode = SPI_Mode_Master;						// 工作模式,主SPI
	SPI_InitStruct.SPI_NSS = SPI_NSS_Soft;
	SPI_Init(SPI2, &SPI_InitStruct);
	SPI_NSSInternalSoftwareConfig(SPI2, SPI_NSSInternalSoft_Set);
	SPI_Cmd(SPI2, ENABLE);
}

/**
 * @brief 修改SPI波特率预分频
 *
 * @param Speed
 * @return uint16_t
 */
int16_t SPI_Set_Speed(uint16_t Speed)
{
	int16_t Data;
	Data = SPI_FLASH_WaitBusy();
	if (Data < 0)
	{
		return -1;
	}

	SPI_Cmd(SPI2, DISABLE);
	SPI_InitStruct.SPI_BaudRatePrescaler = Speed;
	SPI_Init(SPI2, &SPI_InitStruct);
	SPI_Cmd(SPI2, ENABLE);
	return 0;
}

/**
 * @brief 交换一个字节
 *
 * @param SendData
 * @return int16_t
 */
int16_t SPI_FLASH_ReadWriteByte(u8 SendData)
{
	u8 count = 0;
	while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET)
	{
		count++;
		if (count > 200)
		{
			return -1;
		}
	}

	SPI_I2S_SendData(SPI2, SendData);
	count = 0;
	while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_RXNE) == RESET)
	{
		count++;
		if (count > 200)
		{
			return -1;
		}
	}

	return SPI_I2S_ReceiveData(SPI2); // 返回通过SPI接收的数据
}
/**
 * @brief 读取W25Q64ID
 *
 * @return int32_t
 */
int32_t SPI_FLASH_ReadID(void)
{
	u16 Temp = 0;
	int16_t Data1;
	int16_t Data2;
	
	SPI_FLASH_CS(0);
	if (SPI_FLASH_ReadWriteByte(W25X_ManufactDeviceID) == -1)
	{
		SPI_FLASH_CS(1);
		return -1;
	}

	for (int i = 0; i < 3; i++)
	{
		if (SPI_FLASH_ReadWriteByte(0x00) == -1)
		{
			SPI_FLASH_CS(1);
			return -1;
		}
	}

	Data1 = SPI_FLASH_ReadWriteByte(0xff);
	if (Data1 == -1)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	Temp |= (u16)Data1 << 8;

	Data2 = SPI_FLASH_ReadWriteByte(0xff);
	if (Data2 == -1)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	Temp |= (u16)Data2;
	SPI_FLASH_CS(1);
	return Temp;
}

/**
 * @brief 读状态寄存器
 *
 * @return int16_t
 */
int16_t SPI_FLASH_ReadStatusReg(void)
{
	SPI_FLASH_CS(0);
	int16_t Data;
	Data = SPI_FLASH_ReadWriteByte(W25X_ReadStatusReg);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}

	Data = SPI_FLASH_ReadWriteByte(0XFF);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	SPI_FLASH_CS(1);
	return Data;
}

/**
 * @brief 写状态寄存器
 *
 * @param Byte
 */
int16_t SPI_FLASH_Write_SR(u8 Byte)
{
	int16_t Data;
	Data = SPI_FLASH_WaitBusy();
	if (Data < 0)
	{
		return -1;
	}
	Data = SPI_FLASH_CheckWriteEnable();
	if (Data < 0)
	{
		return -1;
	}

	SPI_FLASH_CS(0);
	Data = SPI_FLASH_ReadWriteByte(W25X_WriteStatusReg);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	Data = SPI_FLASH_ReadWriteByte(Byte);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	SPI_FLASH_CS(1);

	Data = SPI_FLASH_WaitBusy();
	if (Data < 0)
	{
		return -1;
	}
	return 0;
}

/**
 * @brief 写使能
 * @return 0 成功，-1 失败
 */
int16_t SPI_FLASH_WriteEnable(void)
{
	int16_t Data;
	u8 count = 0;
	SPI_FLASH_CS(0);
	Data = SPI_FLASH_ReadWriteByte(W25X_WriteEnable);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	SPI_FLASH_CS(1);

	while (1)
	{
		Data = SPI_FLASH_ReadStatusReg();
		if (Data < 0)
		{
			return -1;
		}
		if (Data & W25X_WEL)
		{
			return 0;
		}

		count++;
		if (count >= 20)
		{
			return -1;
		}
	}
}

/**
 * @brief 检查写使能
 *
 * @return int16_t 成功0 失败-1
 */
int16_t SPI_FLASH_CheckWriteEnable(void)
{
	int16_t Data;

	Data = SPI_FLASH_WriteEnable();
	if (Data < 0)
	{
		return -1;
	}
	Data = SPI_FLASH_ReadStatusReg();

	if (Data < 0)
	{
		return -1;
	}

	if ((Data & 0x02) == RESET)
	{
		return -1;
	}
	return 0;
}

/**
 * @brief 写失能
 *
 * @return int16_t
 */
int16_t SPI_FLASH_WriteDisable(void)
{
	u8 count = 0;
	int16_t Data;
	SPI_FLASH_CS(0);
	Data = SPI_FLASH_ReadWriteByte(W25X_WriteDisable);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}

	SPI_FLASH_CS(1);

	while (1)
	{
		count++;
		Data = SPI_FLASH_ReadStatusReg();
		if (Data < 0)
		{
			return -1;
		}

		if ((Data & W25X_WEL) == 0)
		{
			break;
		}

		if (count >= 20)
		{
			return -1;
		}
	}

	return 0;
}

/**
 * @brief 扇区擦除
 *
 * @param Address
 * @return 成功0 失败-1
 */
int16_t SPI_FLASH_EraseSector(u32 Address)
{
	int16_t Data;
	int16_t num = 2000;

	while (1)
	{
		Data = SPI_FLASH_ReadStatusReg();

		if (Data < 0)
		{
			return -1;
		}
		if ((Data & W25X_BUSY) == RESET)
		{
			break;
		}
		num--;
		if (num < 0)
		{
			return -1;
		}
	}
	Data = SPI_FLASH_CheckWriteEnable();

	if (Data < 0)
	{
		return -1;
	}
	SPI_FLASH_CS(0);
	Data = SPI_FLASH_ReadWriteByte(W25X_SectorErase);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}

	Data = SPI_FLASH_ReadWriteByte(Address >> 16 & 0xFF);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}

	Data = SPI_FLASH_ReadWriteByte(Address >> 8 & 0xFF);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	Data = SPI_FLASH_ReadWriteByte(Address & 0xFF);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}

	SPI_FLASH_CS(1);
	num = 2000;
	while (1)
	{
		Data = SPI_FLASH_ReadStatusReg();

		if (Data < 0)
		{
			return -1;
		}
		if ((Data & W25X_BUSY) == RESET)
		{
			break;
		}
		num--;
		if (num < 0)
		{
			return -1;
		}
	}

	return 0;
}

/**
 * @brief 读单字节
 *
 * @param Address
 * @return 成功返回字节,失败-1
 */
int16_t SPI_FLASH_ReadByte(u32 Address)
{
	int16_t Data;
	SPI_FLASH_CS(0);
	Data = SPI_FLASH_ReadWriteByte(W25X_ReadData);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	Data = SPI_FLASH_ReadWriteByte(Address >> 16 & 0xFF);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	Data = SPI_FLASH_ReadWriteByte(Address >> 8 & 0xFF);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	Data = SPI_FLASH_ReadWriteByte(Address & 0xFF);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	Data = SPI_FLASH_ReadWriteByte(0xFF);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	SPI_FLASH_CS(1);
	return Data;
}

/**
 * @brief 指定地址读多字节
 *
 * @param Address
 * @param Buffer
 * @param Length
 * @return 成功0 失败-1
 */
int16_t SPI_FLASH_Read(u32 Address, u8 *Buffer, u32 Length)
{
	int16_t Data;
	SPI_FLASH_CS(0);
	Data = SPI_FLASH_ReadWriteByte(W25X_ReadData);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	Data = SPI_FLASH_ReadWriteByte(Address >> 16 & 0xFF);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	Data = SPI_FLASH_ReadWriteByte(Address >> 8 & 0xFF);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	Data = SPI_FLASH_ReadWriteByte(Address & 0xFF);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}

	for (int i = 0; i < Length; i++)
	{
		Data = SPI_FLASH_ReadWriteByte(0xFF);
		if (Data < 0)
		{
			SPI_FLASH_CS(1);
			return -1;
		}
		Buffer[i] = Data;
	}
	SPI_FLASH_CS(1);
	return 0;
}

/**
 * @brief 指定地址写一个字节
 *
 * @param Address
 * @param Data
 * @return 成功0 失败-1
 */
int16_t SPI_FLASH_WriteByte(u32 Address, u8 Data)
{
	int16_t Res;
	while (1)
	{
		Res = SPI_FLASH_ReadStatusReg(); // 读取状态寄存器
		if (Res < 0)
		{
			return -1;
		}

		if ((Res & W25X_BUSY) == RESET)
		{
			break;
		}
	}
	Res = SPI_FLASH_CheckWriteEnable(); // 写使能并检查
	if (Res < 0)
	{
		return -1;
	}

	SPI_FLASH_CS(0);
	Res = SPI_FLASH_ReadWriteByte(W25X_PageProgram);
	if (Res < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}

	Res = SPI_FLASH_ReadWriteByte(Address >> 16 & 0xFF);
	if (Res < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	Res = SPI_FLASH_ReadWriteByte(Address >> 8 & 0xFF);
	if (Res < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	Res = SPI_FLASH_ReadWriteByte(Address & 0xFF);
	if (Res < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}

	Res = SPI_FLASH_ReadWriteByte(Data);
	if (Res < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	SPI_FLASH_CS(1);

	while (1)
	{
		Res = SPI_FLASH_ReadStatusReg();
		if (Res < 0)
		{
			return -1;
		}

		if ((Res & 0x01) == RESET)
		{
			break;
		}
	}

	return 0;
}

/**
 * @brief 检查busy是否空闲
 *
 * @return 空闲0 非空闲-1
 */
int16_t SPI_FLASH_WaitBusy(void)
{
	u32 count = millis();
	while (1)
	{
		int16_t Data;

		Data = SPI_FLASH_ReadStatusReg();
		if (Data < 0)
		{
			return -1;
		}
		else if ((Data & 0X01) == 0)
		{
			return 0;
		}
		if ((millis() - count) >= FLASH_PAGE_TIMEOUT_MS)
		{
			return -1;
		}
	}
}

/**
 * @brief 页编程(本页)
 *
 * @param Address
 * @param Buffer
 * @param Lenth
 * @return 成功0 失败-1
 */
int16_t SPI_FLASH_WritePage(u32 Address, u8 *Buffer, u32 Length)
{
	int16_t Data;
	u32 PageOffset; // 页偏移量
	u32 PageRemain; // 页剩余容量

	PageOffset = Address & 0xFF;		// 偏移量
	PageRemain = PAGESIZE - PageOffset; // 剩余容量

	if (Length == 0)
	{
		return -1;
	}

	if (Length > PageRemain)
	{
		return -1;
	}

	// 检查写使能和busy位是否空闲
	Data = SPI_FLASH_WaitBusy();
	if (Data < 0)
	{
		return -1;
	}

	Data = SPI_FLASH_CheckWriteEnable();
	if (Data < 0)
	{
		return -1;
	}
	SPI_FLASH_CS(0);								  // 拉低cs
	Data = SPI_FLASH_ReadWriteByte(W25X_PageProgram); // 发送页写入
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}

	Data = SPI_FLASH_ReadWriteByte((Address >> 16) & 0xFF); // 高八位
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	Data = SPI_FLASH_ReadWriteByte((Address >> 8) & 0xFF); // 中八位
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	Data = SPI_FLASH_ReadWriteByte(Address & 0xFF); // 低八位
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}

	for (int i = 0; i < Length; i++) // 循环发送字节
	{
		Data = SPI_FLASH_ReadWriteByte(Buffer[i]);
		if (Data < 0)
		{
			SPI_FLASH_CS(1);
			return -1;
		}
	}
	SPI_FLASH_CS(1);
	Data = SPI_FLASH_WaitBusy(); // 等待忙状态空闲
	if (Data < 0)
	{
		return -1;
	}
	return 0;
}

/**
 * @brief 页编程(可跨页)
 *
 * @param Address
 * @param Buffer
 * @param Length
 * @return 成功0 失败-1
 */
int16_t SPI_FLASH_Write(u32 Address, u8 *Buffer, u32 Length)
{

	int16_t Res;
	while (Length > 0)
	{
		u32 PageOffset = Address & 0xFF;							   // 页偏移量
		u32 PageRemain = PAGESIZE - PageOffset;						   // 页剩余容量
		u32 WriteLength = (Length < PageRemain) ? Length : PageRemain; // 本次写入长度

		Res = SPI_FLASH_WritePage(Address, Buffer, WriteLength);
		if (Res < 0)
		{
			return -1;
		}

		Address += WriteLength;
		Buffer += WriteLength;
		Length -= WriteLength;
	}

	return 0;
}

/**
 * @brief 写一个扇区(单)
 *
 * @param Address 地址
 * @param Buffer 	要写的数据
 * @param Length 	长度
 * @return int16_t
 */
int16_t SPI_FLASH_WriteSector(u32 Address, u8 *Buffer, u32 Length)
{
	int16_t Data;
	u32 SectorOffset = Address & (SECTORSIZE - 1); // 扇区偏移量
	u32 SectorRemain = SECTORSIZE - SectorOffset;  // 剩余容量
	u32 SectorFirst = Address & ~(SECTORSIZE - 1); // 扇区首地址

	if (Length == 0 || Length > SectorRemain || Buffer == NULL)
	{
		return -1;
	}

	Data = SPI_FLASH_Read(SectorFirst, SectorBuf, SECTORSIZE);
	if (Data < 0)
	{
		return -1;
	}

	memcpy(SectorBuf + SectorOffset, Buffer, Length);

	Data = SPI_FLASH_EraseSector(SectorFirst);
	if (Data < 0)
	{
		return -1;
	}

	Data = SPI_FLASH_Write(SectorFirst, SectorBuf, SECTORSIZE);
	if (Data < 0)
	{
		return -1;
	}

	return 0;
}

/**
 * @brief 写扇区可跨扇区
 *
 * @param Address
 * @param Buffer
 * @param Length
 * @return int16_t
 */
int16_t SPI_FLASH_WriteMoreiSector(u32 Address, u8 *Buffer, u32 Length)
{
	int16_t Data;

	u32 SectorOffset;
	u32 SectorRemain;
	u32 WriteLength;
	if (Length == 0 || Buffer == NULL)
	{
		return -1;
	}

	while (Length > 0)
	{
		// 扇区偏移量
		SectorOffset = Address & (SECTORSIZE - 1);
		// 扇区剩余容量
		SectorRemain = SECTORSIZE - SectorOffset;
		// 本次写入长度
		WriteLength = (Length < SectorRemain) ? Length : SectorRemain;

		Data = SPI_FLASH_WriteSector(Address, Buffer, WriteLength);

		if (Data < 0)
		{
			return -1;
		}

		// 更新 Address、Buffer、Length
		Address += WriteLength;
		Buffer += WriteLength;
		Length -= WriteLength;
		if (Length > 0)
		{
			USART_Printf(USART_DEBUG, "Next Sector\r\n");
		}
	}

	return 0;
}

/**
 * @brief 擦除芯片
 *
 */
int16_t SPI_FLASH_EraseChip(void)
{
	int16_t Data;
	Data = SPI_FLASH_WaitBusy(); // 等待空闲
	if (Data < 0)
	{
		return -1;
	}

	Data = SPI_FLASH_CheckWriteEnable();
	if (Data < 0)
	{
		return -1;
	}
	
	SPI_FLASH_CS(0);
	Data = SPI_FLASH_ReadWriteByte(W25X_ChipErase);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	SPI_FLASH_CS(1);

	Data = SPI_FLASH_WaitBusy(); // 等待擦除完成
	if (Data < 0)
	{
		return -1;
	}
	return 0;
}

/**
 * @brief 进入掉电模式
 * 
 * @return 0 
 */
int16_t SPI_FLASH_PowerDown(void)
{
	int16_t Data;
	Data = SPI_FLASH_WaitBusy();
	if (Data < 0)
	{
		return -1;
	}

	SPI_FLASH_CS(0);
	Data = SPI_FLASH_ReadWriteByte(W25X_PowerDown);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	SPI_FLASH_CS(1);
	Delay_ms(1);
	return 0;
}


/**
 * @brief 唤醒FLASH
 * 
 * @return int16_t 
 */
int16_t SPI_FLASH_WakeUp(void)
{
	int16_t Data;
	SPI_FLASH_CS(0);
	Data = SPI_FLASH_ReadWriteByte(W25X_ReleasePowerDown);
	if (Data < 0)
	{
		SPI_FLASH_CS(1);
		return -1;
	}
	SPI_FLASH_CS(1);
	Delay_ms(1);
	return 0;
}

