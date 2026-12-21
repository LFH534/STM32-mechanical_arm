#ifndef APP_SERVO_H
#define APP_SERVO_H
#include "main.h"

#define ACTION_SIZE 256     // 一个动作组的存储大小
#define PRE_CMD_SIZE 128    //预命令大小
#define CMD_RETURN_SIZE 1024    //保存命令大小
#define FLAG_VERIFY 0x25    //校验标志


typedef struct 
{
    u32 version;    //版本号
    u32 record_number;  //记录编号
    u8 pre_cmd[PRE_CMD_SIZE+1]; //开机预存命令,最后一个字节命令校验标志
    int diff[SERVO_NUM];     //舵机偏差数组
    u8 flag;    //数据有效标志
}Servo_Info_t;

void Parse_action(u8 *str);
void Send_action(u8 *str);
int16_t APP_SERVO_Init(void);
void Save_action(u8 *str);
void Loop_action(void);
void Parse_cmd(u8 *cmd);

#endif
