#ifndef H_USART_H
#define H_USART_H

#define USART_DEBUG USART1 // 调试串口
#define UART_BUF_SIZE 1024 // 最大接收字节数

typedef enum
{
    RX_WAIT_HEAD, // 等待接收
    RX_RECEIVING  // 正在接收
} RX_Status_t;

typedef enum
{
    MODE_CMD,    // 命令模式
    MODE_SINGLE, // 单舵机模式
    MODE_MULTI,  // 多舵机模式
    MODE_SAVE    // 保存动作组模式
} Mode_t;

extern RX_Status_t USART1_rx;                     // 串口1接受状态
extern Mode_t USART1_md;                          // 串口1模式
extern RX_Status_t USART3_rx;                     // 串口3接受状态
extern Mode_t USART3_md;                          // 串口3模式
extern uint8_t USART1_Receive_buf[UART_BUF_SIZE]; // 串口1接受缓冲最大字节
extern uint8_t USART3_Receive_buf[UART_BUF_SIZE]; // 串口3接受缓冲最大字节
extern u8 volatile USART1_Get_OK;                 // 串口1接收完成标记
extern u8 volatile USART3_Get_OK;                 // 串口3接收完成标记

// 串口控制
#define interrupt_open() \
    {                    \
        __enable_irq();  \
    } // 全局中断使能
#define USART1_OPEN() {USART_ITConfig(USART1, ENABLE)}
#define USART1_CLOSE() {USART_ITConfig(USART1, DISABLE)}
#define USART3_OPEN() {USART_ITConfig(USART3, ENABLE)}
#define USART3_CLOSE() {USART_ITConfig(USART3, DISABLE)}

// 串口相关函数
void USART1_Init(u32 baud);
void USART3_Init(u32 baud);
void USART_SendString(USART_TypeDef *USARTx, unsigned char *str); // 发送字符串
void USART_SendNum(USART_TypeDef *USARTx, int num);               // 发送数字
void USART_Printf(USART_TypeDef *USARTx, char *fmt, ...);         // 格式化打印

#endif
