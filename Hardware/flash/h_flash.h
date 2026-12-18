#ifndef H_FLASH_H
#define H_FLASH_H
/******** W25Q 系列指令 ********/
#define W25X_WriteEnable       0x06  // 写使能
#define W25X_WriteDisable      0x04  // 写禁止
#define W25X_ReadStatusReg     0x05  // 读取状态寄存器
#define W25X_WriteStatusReg    0x01  // 写状态寄存器
#define W25X_ReadData          0x03  // 读取数据
#define W25X_FastReadData      0x0B  // 快速读取
#define W25X_FastReadDual      0x3B  // 双线快速读取
#define W25X_PageProgram       0x02  // 页写入
#define W25X_SectorErase       0x20  // 扇区擦除
#define W25X_BlockErase        0xD8  // 块擦除
#define W25X_ChipErase         0xC7  // 芯片擦除
#define W25X_PowerDown         0xB9  // 掉电
#define W25X_ReleasePowerDown  0xAB  // 唤醒
#define W25X_DeviceID          0xAB  // 读取设备 ID
#define W25X_ManufactDeviceID  0x90  // 读取厂商 ID 和设备 ID
#define W25X_JedecDeviceID     0x9F  // 读取 JEDEC ID

#define SPI_FLASH_CS(x) GPIO_WriteBit(GPIOB,GPIO_Pin_12,(BitAction)x)

#define W25X_WEL 0x02
#define W25X_BUSY 0x01

#define PAGESIZE 256
#define SECTORSIZE 4096

#define FLASH_PAGE_TIMEOUT_MS    10
#define FLASH_SECTOR_TIMEOUT_MS  500

static u8 SectorBuf[SECTORSIZE]; // 扇区临时缓冲区

void SPI_FLASH_ON(u8 x);
void SPI_FLASH_Init(void);
int16_t SPI_Set_Speed(uint16_t Speed);
int16_t SPI_FLASH_Write_SR(u8 Byte);
int32_t SPI_FLASH_ReadID(void);
int16_t SPI_FLASH_ReadStatusReg(void);
int16_t SPI_FLASH_WriteEnable(void);
int16_t SPI_FLASH_CheckWriteEnable(void);
int16_t SPI_FLASH_WriteDisable(void);
int16_t SPI_FLASH_EraseSector(u32 Address);
int16_t SPI_FLASH_ReadByte(u32 Address);
int16_t SPI_FLASH_Read(u32 Address, u8 *Buffer, u32 Length);
int16_t SPI_FLASH_WriteByte(u32 Address, u8 Data);
int16_t SPI_FLASH_Write(u32 Address, u8 *Buffer, u32 Length);
int16_t SPI_FLASH_WaitBusy(void);
int16_t SPI_FLASH_WritePage(u32 Address,u8 *Buffer,u32 Lenth);
int16_t SPI_FLASH_WriteSector(u32 Address,u8 *Buffer,u32 Lenth);
int16_t SPI_FLASH_WriteMoreiSector(u32 Address, u8 *Buffer, u32 Length);
int16_t SPI_FLASH_ReadWriteByte(u8 SendData);
int16_t SPI_FLASH_EraseChip(void);
#endif
