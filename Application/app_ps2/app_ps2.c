#include "main.h"

typedef struct
{
    const char *press;   // 按下发送
    const char *release; // 松开发送
} KeyCmd;

// 红灯模式按键映射表
static const KeyCmd PS2_RedCmd[16] =
    {
        {"#005P0600T2000!", "#005PDST!"}, // L2
        {"#005P2400T2000!", "#005PDST!"}, // R2
        {"#004P0600T2000!", "#004PDST!"}, // L1
        {"#004P2400T2000!", "#004PDST!"}, // R1
        {"#002P2400T2000!", "#002PDST!"}, // Y
        {"#003P0600T2000!", "#003PDST!"}, // B
        {"#002P0600T2000!", "#002PDST!"}, // A
        {"#003P2400T2000!", "#003PDST!"}, // X
        {"$DJR!", NULL},                  // SELECT
        {NULL, NULL},                     // L3
        {NULL, NULL},                     // R3
        {"$DJR!", NULL},                  // START
        {"#001P0600T2000!", "#001PDST!"}, // ↑
        {"#000P2400T2000!", "#000PDST!"}, // →
        {"#001P2400T2000!", "#001PDST!"}, // ↓
        {"#000P0600T2000!", "#000PDST!"}, // ←
};
/*
// 绿灯模式按键映射表
static const KeyCmd PS2_GreenCmd[16] =
    {
        {"$DCR:0,500,500,0!", "$DCR:0,0,0,0!"},             // L2
        {"$DCR:500,0,0,500!", "$DCR:0,0,0,0!"},             // R2
        {"$DCR:0,1000,1000,0!", "$DCR:0,0,0,0!"},           // L1
        {"$DCR:1000,0,0,1000!", "$DCR:0,0,0,0!"},           // R1
        {"$DCR:1000,1000,1000,1000!", "$DCR:0,0,0,0!"},     // Y
        {"$DCR:1000,-1000,-1000,1000!", "$DCR:0,0,0,0!"},   // B
        {"$DCR:-1000,-1000,-1000,-1000!", "$DCR:0,0,0,0!"}, // A
        {"$DCR:-1000,1000,1000,-1000!", "$DCR:0,0,0,0!"},   // X
        {"$DJR!", NULL},                                    // SELECT
        {NULL, NULL},                                       // L3
        {NULL, NULL},                                       // R3
        {"$DJR!", NULL},                                    // START
        {"$DCR:500,500,500,500!", "$DCR:0,0,0,0!"},         // ↑
        {"$DCR:500,-500,500,-500!", "$DCR:0,0,0,0!"},       // →
        {"$DCR:-500,-500,-500,-500!", "$DCR:0,0,0,0!"},     // ↓
        {"$DCR:-500,500,-500,500!", "$DCR:0,0,0,0!"},       // ←
};
*/
void APP_PS2_Init(void)
{
    PS2_Init();
}

void APP_PS2_Run(void)
{
    static u8 Key_bak[2] = {0xFF, 0xFF}; // 默认松开
    static u32 time_count = 0;
    static u8 beep_flag = 0;
    static u32 beep_time = 0;
    // 非阻塞蜂鸣器
    if ((millis() - beep_time) >= 50 && beep_flag == 1)
    {
        beep_flag = 0;
        BEEP_OFF();
    }

    if (millis() - time_count >= 50)
    {
        time_count = millis();
        PS2_ReadData();

        if (PS2_Data[2] != 0x5A) // 手柄数据异常
        {
            return;
        }

        if (Key_bak[0] != PS2_Data[3] || Key_bak[1] != PS2_Data[4]) // 对比按键值是否相同
        {
            // for (int i = 0; i < 9; i++)
            // {
            //     USART_Printf(USART_DEBUG, "%02x ", PS2_Data[i]);
            // }
            // USART_Printf(USART_DEBUG, "\r\n");

            // PS2_Data[3]、[4] 保存16个按键状态，PS2_Data[1] 保存手柄模式
            Parse_PS2(PS2_Data + 3, PS2_Data[1]);
            Key_bak[0] = PS2_Data[3];
            Key_bak[1] = PS2_Data[4];
            beep_time = millis();
            beep_flag = 1;
            BEEP_ON();
        }
    }
}

void Parse_PS2(u8 *buf, u8 mode)
{
    static u16 bak = 0xFFFF; // 上一次按键状态
    u16 temp;                // 当前按键状态
    u16 change;              // 发生变化的按键

    temp = buf[0] << 8 | buf[1];
    change = bak ^ temp; // 找出不相同的位并置1

    for (u8 i = 0; i < 16; i++)
    {
        const char *action = NULL;
        if (change & (1 << i)) // 不同那一位为1 判断哪一位发生变化
        {
            if ((temp & (1 << i)) == 0) // 按下
            {
                if (mode == 0x73) // 红灯模式
                {
                    action = PS2_RedCmd[i].press;
                    if (action == NULL)
                    {
                        continue;
                    }
                    USART_Printf(USART_DEBUG, "%s\r\n", action);
                }
                // else if (mode == 0x41) // 绿灯模式
                // {
                //     action = PS2_GreenCmd[i].press;
                // }
            }
            else // 松开
            {
                if (mode == 0x73) // 红灯模式
                {
                    action = PS2_RedCmd[i].release;
                    if (action == NULL)
                    {
                        continue;
                    }
                    USART_Printf(USART_DEBUG, "%s\r\n", action);
                }
                // else if (mode == 0x41) // 绿灯模式
                // {
                //     action = PS2_GreenCmd[i].release;
                // }
            }

            if (action[0] == '#' && action[4] == 'P' && action[9] == 'T' && action[14] == '!')
            {
                Parse_action((u8 *)action);
            }

            else if (action[0] == '#' && action[4] == 'P' && action[5] == 'D' && action[6] == 'S' && action[7] == 'T' && action[8] == '!')
            {
                Parse_action((u8 *)action);
            }
            else if (strcmp(action, "$DJR!") == 0)
            {
                Parse_cmd((u8 *)action);
            }
        }
    }
    bak = temp; // 更新上一次按键状态
}
