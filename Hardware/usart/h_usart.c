#include "main.h"

RX_Status_t USART1_rx = RX_WAIT_HEAD;      // 串口1接受状态
Mode_t USART1_md = MODE_CMD;               // 串口1模式
RX_Status_t USART3_rx = RX_WAIT_HEAD;      // 串口2接受状态
Mode_t USART3_md = MODE_CMD;               // 串口2模式
u8 USART1_Receive_buf[UART_BUF_SIZE]; // 串口1接受缓冲最大字节
u8 USART3_Receive_buf[UART_BUF_SIZE]; // 串口2接受缓冲最大字节
u8 volatile USART1_Get_OK = 0;             // 串口1接收完成标记
u8 volatile USART3_Get_OK = 0;             // 串口2接收完成标记

/**
 * @brief 串口1初始化
 *
 * @param baud 波特率
 */
void USART1_Init(u32 baud)
{

    // 时钟配置
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1, ENABLE);

    // GPIO初始化
    // 发送引脚
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP; // 复用推挽
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);
    // 接收引脚
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING; // 浮空输入
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_10;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    // 串口初始化
    USART_InitTypeDef USART_Struct;
    USART_Struct.USART_BaudRate = baud;
    USART_Struct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_Struct.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_Struct.USART_Parity = USART_Parity_No;
    USART_Struct.USART_StopBits = USART_StopBits_1;
    USART_Struct.USART_WordLength = USART_WordLength_8b;
    USART_Init(USART1, &USART_Struct);

    // NVIC中断配置
    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1;  //抢占优先级
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0; //相应优先级
    NVIC_Init(&NVIC_InitStruct);

    // 关闭发送中断,开启接收中断
    USART_ITConfig(USART1, USART_IT_TXE, DISABLE);
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART1, ENABLE);
}

/**
 * @brief 串口3初始化
 *
 * @param baud 波特率
 */
void USART3_Init(u32 baud)
{
    // 时钟使能
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);
    // GPIO初始化
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_11;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    // 串口初始化
    USART_InitTypeDef Usart_InitStruct;
    Usart_InitStruct.USART_BaudRate = baud;
    Usart_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    Usart_InitStruct.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    Usart_InitStruct.USART_Parity = USART_Parity_No;
    Usart_InitStruct.USART_StopBits = USART_StopBits_1;
    Usart_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_Init(USART3, &Usart_InitStruct);

    // 配置中断
    NVIC_InitTypeDef NVIC_IntiStruct;
    NVIC_IntiStruct.NVIC_IRQChannel = USART3_IRQn;
    NVIC_IntiStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_IntiStruct.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_IntiStruct.NVIC_IRQChannelSubPriority = 2;
    NVIC_Init(&NVIC_IntiStruct);

    // 关闭发送中断,开启接收中断
    USART_ITConfig(USART3, USART_IT_TXE, DISABLE);
    USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART3, ENABLE);
}

/**
 * @brief 发送一个字节
 *
 * @param USARTx   串口
 * @param data 字节
 */
void USART_SendByte(USART_TypeDef *USARTx, u8 data)
{
    while (USART_GetFlagStatus(USARTx, USART_FLAG_TXE) == RESET);
    USART_SendData(USARTx, data);
}

/**
 * @brief 发送字符串
 *
 * @param USART 串口
 * @param str 字符
 */
void USART_SendString(USART_TypeDef *USARTx, unsigned char *str)
{
    u16 i = 0;
    while (str[i] != '\0')
    {
        USART_SendByte(USARTx, str[i]);
        i++;
    }
    while (USART_GetFlagStatus(USARTx, USART_FLAG_TC) == RESET);
}

/**
 * @brief 发送数字
 *
 * @param USARTx
 * @param num
 */
void USART_SendNum(USART_TypeDef *USARTx, int num)
{
    static u8 str[20];
    sprintf((char *)str, "%d", num);
    USART_SendString(USARTx, str);
}

/**
 * @brief 格式化打印
 *
 * @param USARTx
 * @param fmt
 * @param ...
 */
void USART_Printf(USART_TypeDef *USARTx, char *fmt, ...)
{
    unsigned char USART_PrintfBuf[256];
    va_list ap;
    unsigned char *pStr = USART_PrintfBuf;
    va_start(ap, fmt);
    vsnprintf((char *)USART_PrintfBuf, sizeof(USART_PrintfBuf), fmt, ap);
    va_end(ap);

    while (*pStr != 0)
    {
        while (USART_GetFlagStatus(USARTx, USART_FLAG_TXE) == RESET)
            ;
        USART_SendData(USARTx, *pStr++);
    }
    while (USART_GetFlagStatus(USARTx, USART_FLAG_TC) == RESET)
        ;
}

/**
 * @brief 重写fputc
 *
 * @param ch
 * @param f
 * @return int
 */
int fputc(int ch, FILE *f)
{
    while ((USART1->SR & 0x40) == 0)
    {
    }
    USART1->DR = (u8)ch;
    return ch;
}

/**
 * @brief 串口1中断处理函数
 *
 * 命令模式:以$开头，如$XXX!，这里设置uartlmode=1。
 * 单舵机模式:以#开头，如#000P1500T1000!，这里设置uart1_mode=2。
 * 多舵机模式:以{开头，如{#000P1500T1000!#001P1500T1000!}，这里设置uartl_mode = 3.
 * 保存动作组模式:以〈开头，如〈G0000#000P1500T1000!#001P1500T1000!B000!〉，带有组序号(可以忽略)，这里设置uartlmode=4。
 */

void USART1_IRQHandler(void)
{
    u8 sbuf_bak;
    static u16 buf_index = 0;
    if (USART_GetFlagStatus(USART1, USART_FLAG_RXNE) == SET)
    {
        USART_ClearITPendingBit(USART1, USART_IT_RXNE);
        sbuf_bak = USART_ReceiveData(USART1);
        if (USART1_Get_OK)
        {
            return;
        }

        switch (USART1_rx)
        {
        case RX_WAIT_HEAD:
            // 根据第一个字符判断模式
            // '$' -> MODE_CMD
            switch (sbuf_bak)
            {
            case '$':
                USART1_md = MODE_CMD;
                USART1_rx = RX_RECEIVING;
                break;
            // '#' -> MODE_SINGLE
            case '#':
                USART1_md = MODE_SINGLE;
                USART1_rx = RX_RECEIVING;
                break;
            // '{' -> MODE_MULTI
            case '{':
                USART1_md = MODE_MULTI;
                USART1_rx = RX_RECEIVING;
                break;
            // '<' -> MODE_SAVE
            case '<':
                USART1_md = MODE_SAVE;
                USART1_rx = RX_RECEIVING;
                break;

            default:
                break;
            }

            // 保存帧头,初始化缓冲区
            if (USART1_rx == RX_RECEIVING)
            {
                buf_index = 0;
                USART1_Receive_buf[buf_index++] = sbuf_bak;
            }
            break;

        case RX_RECEIVING:

            if (buf_index >= UART_BUF_SIZE - 1)
            {
                buf_index = 0;
                USART1_rx = RX_WAIT_HEAD;
                break;
            }

            USART1_Receive_buf[buf_index++] = sbuf_bak;
            // 根据当前模式处理接收的数据
            switch (USART1_md)
            {
            case MODE_CMD:
                if (sbuf_bak == '!')
                {
                    USART1_Get_OK = 1;
                }

                break;

            case MODE_SINGLE:
                if (sbuf_bak == '!')
                {
                    USART1_Get_OK = 1;
                }
                break;

            case MODE_MULTI:
                if (sbuf_bak == '}')
                {
                    USART1_Get_OK = 1;
                }

                break;

            case MODE_SAVE:
                if (sbuf_bak == '>')
                {
                    USART1_Get_OK = 1;
                }

                break;
            }

            if (USART1_Get_OK == 1)
            {
                USART1_Receive_buf[buf_index] = '\0';
                USART1_rx = RX_WAIT_HEAD;
            }

            break;
        }
    }
}

void USART3_IRQHandler(void)
{
    u8 sbuf_bak;
    static u16 buf_index = 0;

    if (USART_GetFlagStatus(USART3, USART_FLAG_RXNE) == SET)
    {
        sbuf_bak = USART_ReceiveData(USART3);

        switch (USART3_rx)
        {
        case RX_WAIT_HEAD: // 等待接收

            switch (sbuf_bak)
            {
            case '$': // 命令模式
                USART3_md = MODE_CMD;
                USART3_rx = RX_RECEIVING;
                break;
            case '#':
                USART3_md = MODE_SINGLE;
                USART3_rx = RX_RECEIVING;
                break;
            case '{':
                USART3_md = MODE_MULTI;
                USART3_rx = RX_RECEIVING;
                break;
            case '<':
                USART3_md = MODE_SAVE;
                USART3_rx = RX_RECEIVING;
                break;

            default:
                break;
            }
            if (USART3_rx == RX_RECEIVING)
            {
                buf_index = 0;
                USART3_Receive_buf[buf_index++] = sbuf_bak;
            }

            break;
        case RX_RECEIVING: // 正在接收
            if (buf_index >= UART_BUF_SIZE - 1)
            {
                USART3_rx = RX_WAIT_HEAD;
                USART3_md = MODE_CMD;
                buf_index = 0;
                break;
            }

            USART3_Receive_buf[buf_index++] = sbuf_bak;
            switch (USART3_md)
            {
            case MODE_CMD:
                if (sbuf_bak == '!')
                {
                    USART3_Get_OK = 1;
                }

                break;
            case MODE_SINGLE:
                if (sbuf_bak == '!')
                {
                    USART3_Get_OK = 1;
                }
                break;
            case MODE_MULTI:
                if (sbuf_bak == '}')
                {
                    USART3_Get_OK = 1;
                }
                break;
            case MODE_SAVE:
                if (sbuf_bak == '>')
                {
                    USART3_Get_OK = 1;
                }
                break;
            default:
                break;
            }
            
            if (USART3_Get_OK == 1)
            {
                USART3_Receive_buf[buf_index] = '\0';
                USART3_rx = RX_WAIT_HEAD;
                USART3_md = MODE_CMD;
                buf_index = 0;
            }

            break;
        default:
            break;
        }
    }
}

