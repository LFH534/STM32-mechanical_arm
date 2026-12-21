#include "main.h"

#define SERVO_INFO_ADDR (0x800000 - SECTORSIZE) // 最后一个扇区起始地址

/*内部调用函数*/

static int16_t Save_Servo_Info(void);
static int16_t Read_Servo_Info(void);
static void Print_group(int start, int end);
static void Do_group_once(int gid);
static uint16_t GetMaxTime(u8 *str);

Servo_Info_t Servo_Info;

static u32 action_time = 0; // 当前动作组的最长运动时间（ms）

typedef struct
{
	int start;	   // 起始组号
	int end;	   // 结束组号
	int times;	   // 设定循环次数，0 表示无限循环
	int current;   // 下一次要执行的组号
	int remain;	   // 剩余次数
	u8 run_status; // 0 停止，1 运行
} Group_t;

static Group_t Group;

void Send_action(u8 *str)
{
	USART1_Get_OK = 1;			   // 转发期间丢弃 USART1 收到的新字节
	USART_SendString(USART3, str); // 通过 USART3 转发指令给总线舵机
	USART1_Get_OK = 0;			   // 允许接收中断继续写入缓冲区
}

/**
 * @brief 转发动作指令到总线舵机，并解析本地 PWM 舵机参数
 * 1.判断是否为配置偏移量
 * 2.判断是否原地停止执行
 * 3.舵机正常执行
 * @param USARTx_Receive_buf 动作指令字符串，可来自串口或 Flash
 *
 * #000P1500T1500!    0 号舵机用 1500 ms 移到中位
 * {#000P1400T1000!#001P1600T1500!}       同时控制两台舵机
 * {G0002#000P1400T1000!#001P1600T1500!}  第 2 组的执行格式
 * #000PSCK+100!      设置正偏差
 * #000PSCK-100!      设置负偏差
 * #000PSCK+000!      清零偏差
 * #000PDST!          0 号舵机原地停止
 * #255PDST!          全部舵机原地停止

 */
void Parse_action(u8 *USARTx_Receive_buf)
{
	Send_action(USARTx_Receive_buf); // 发送指令到总线舵机
	u16 index, time = 0, i = 0;
	int diff;			// 偏移量
	int USART_Recv_len; // 动作指令字符串长度
	float pwm;

	// #000PSCK+000!
	if (USARTx_Receive_buf[0] == '#' && USARTx_Receive_buf[4] == 'P' && USARTx_Receive_buf[5] == 'S' && USARTx_Receive_buf[6] == 'C' && USARTx_Receive_buf[7] == 'K' && USARTx_Receive_buf[12] == '!')
	{
		// 提取舵机编号
		index = (USARTx_Receive_buf[1] - '0') * 100 + (USARTx_Receive_buf[2] - '0') * 10 + (USARTx_Receive_buf[3] - '0');
		// 提取偏差值
		diff = (USARTx_Receive_buf[9] - '0') * 100 + (USARTx_Receive_buf[10] - '0') * 10 + (USARTx_Receive_buf[11] - '0');

		if (diff >= -500 && diff <= 500 && index < SERVO_NUM)
		{
			// 如果是负数则提取偏差值后取反
			if (USARTx_Receive_buf[8] == '-')
			{
				diff = -diff;
			}
			// 从当前脉宽中减去旧偏差，再加上新偏差
			pwm = Servo[index].current = Servo[index].current - Servo_Info.diff[index] + diff;

			if (pwm > 2490)
				pwm = 2490;
			else if (pwm < 510)
				pwm = 510;

			// 将偏差值保存到结构体
			Servo_Info.diff[index] = diff;
			Servo_MoveTo(index, pwm, 0);
			// 将配置写入 Flash
			Save_Servo_Info();
		}
	} // 原地停止执行#000PDST!
	else if (USARTx_Receive_buf[0] == '#' && USARTx_Receive_buf[4] == 'P' && USARTx_Receive_buf[5] == 'D' && USARTx_Receive_buf[6] == 'S' && USARTx_Receive_buf[7] == 'T' && USARTx_Receive_buf[8] == '!')
	{
		index = (USARTx_Receive_buf[1] - '0') * 100 + ((USARTx_Receive_buf[2] - '0') * 10) + (USARTx_Receive_buf[3] - '0');

		if (index < SERVO_NUM)
		{
			Servo[index].step = 0;
			Servo[index].target = Servo[index].current;
		}
		else if (index == 255)
		{
			for (index = 0; index < SERVO_NUM; index++)
			{
				Servo[index].step = 0;
				Servo[index].target = Servo[index].current;
			}
		}
	}
	else
	{
		USART_Recv_len = strlen((char *)USARTx_Receive_buf);
		while (USARTx_Receive_buf[i] && USART_Recv_len >= i)
		{
			if (USARTx_Receive_buf[i] == '#')
			{
				index = 0;
				i++;
				while (USARTx_Receive_buf[i] && USARTx_Receive_buf[i] != 'P')
				{
					index = index * 10 + USARTx_Receive_buf[i] - '0';
					i++;
				}
			}
			else if (USARTx_Receive_buf[i] == 'P')
			{
				pwm = 0;
				i++;
				while (USARTx_Receive_buf[i] && USARTx_Receive_buf[i] != 'T')
				{
					pwm = pwm * 10 + USARTx_Receive_buf[i] - '0';
					i++;
				}
			}
			else if (USARTx_Receive_buf[i] == 'T')
			{
				time = 0;
				i++;
				while (USARTx_Receive_buf[i] && USARTx_Receive_buf[i] != '!')
				{
					time = time * 10 + USARTx_Receive_buf[i] - '0';
					i++;
				}
				//printf("index:%d pwm:%f time:%d\r\n", index, pwm, time);
				if (index == 255)
				{
					for (index = 0; index < SERVO_NUM; index++)
					{
						Servo_MoveTo(index, pwm + Servo_Info.diff[index], time);
					}
				}
				else if (index < SERVO_NUM)
				{
					pwm += Servo_Info.diff[index];
					Servo_MoveTo(index, pwm, time);
				}
			}
			else
			{
				i++;
			}
		}
	}
	return;
}

/**
 * @brief 保存机械臂配置参数
 *
 * @return 保存成功返回 0，写入失败返回 -1
 */
static int16_t Save_Servo_Info(void)
{
	Servo_Info.flag = FLAG_VERIFY; // 配置有效标志
	int16_t Recv = SPI_FLASH_WriteSector(SERVO_INFO_ADDR, (u8 *)&Servo_Info, sizeof(Servo_Info));
	if (Recv < 0)
	{
		return -1;
	}
	USART_Printf(USART_DEBUG, "Save servo info success\r\n");
	return 0;
}

/**
 * @brief 从 Flash 读取配置并检查有效标志
 *
 * @return 读取成功返回 0，读取失败或标志无效返回 -1
 */
static int16_t Read_Servo_Info(void)
{
	Servo_Info_t buf;
	int16_t Recv = SPI_FLASH_Read(SERVO_INFO_ADDR, (u8 *)&buf, sizeof(buf));
	if (Recv < 0)
	{
		return -1;
	}

	if (buf.flag != FLAG_VERIFY)
	{
		return -1;
	}
	Servo_Info = buf;
	return 0;
}

/**
 * @brief 设置各舵机的初始脉宽，并执行有效的开机预存命令
 *
 * @return 始终返回 0，读取失败时使用零偏差并跳过预存命令
 */
int16_t APP_SERVO_Init(void)
{
	if (Read_Servo_Info() < 0)
	{
		memset(&Servo_Info, 0, sizeof(Servo_Info));
	}
	for (u8 index = 0; index < SERVO_NUM; index++)
	{
		Servo_MoveTo(index, 1500 + Servo_Info.diff[index], 0); // 加上偏移量的初始位置
	}

	if (Servo_Info.pre_cmd[PRE_CMD_SIZE] == FLAG_VERIFY)
	{
		if (Servo_Info.pre_cmd[0] == '$')	//开机动作
		{
			Parse_cmd(Servo_Info.pre_cmd);
		}
		else if (Servo_Info.pre_cmd[0] == '{') // 兼容原来的单帧动作
		{
			Parse_action(Servo_Info.pre_cmd);
		}
	}

	return 0;
}

/**
 * @brief 保存动作组，或设置、清除开机预存命令
 *
 * @param str 串口收到的保存指令，普通动作组会原地替换首尾字符
 *
 * 指令示例
 * @verbatim
 * <G0000#000P1500T1000!>                 保存第 0 组
 * <G0002#000P1400T1000!#001P1600T1500!>  保存第 2 组
 * <$G0000#000P1500T1500!>                设置开机单帧动作
 * <$DGT:0-4,1!>                          开机执行第 0 至 4 组一次
 * <$!>                                   清除开机动作
 * @endverbatim
 */
void Save_action(u8 *str)
{
	Group.run_status = 0;	//结束旧循环避免新动作被旧动作组执行	
	// 清除开机预存命令	<$!>
	if (str[0] == '<' && str[1] == '$' && str[2] == '!' && str[3] == '>')
	{
		memset(&Servo_Info.pre_cmd[PRE_CMD_SIZE], 0, sizeof(Servo_Info.pre_cmd[PRE_CMD_SIZE]));
		if (Save_Servo_Info()==0)
		{
			USART_Printf(USART_DEBUG,"@CLEAR PRE_CMD OK!");
		}else
		{
			USART_Printf(USART_DEBUG,"E");
			return;
		}
		
		return;
	}
	// 保存开机预存命令，例如 <$DGT:0-4,1!>
	else if (str[0] == '<' && str[1] == '$')
	{
		int len = strlen((char *)str);

		// 禁止预存复位命令，避免上电后反复重启
		if (len < 5 || len >= PRE_CMD_SIZE || str[len - 2] != '!' ||
			str[len - 1] != '>' || strcmp((char *)str, "<$RST!>") == 0)
		{
			USART_Printf(USART_DEBUG, "E");
			return;
		}

		// 去掉首尾的 < >，保留 $ 开头的命令
		memset(Servo_Info.pre_cmd, 0, sizeof(Servo_Info.pre_cmd));
		memcpy(Servo_Info.pre_cmd, str + 1, len - 2);

		// 单帧动作仍按 {G...} 保存
		if (len > 8 && str[2] == 'G' && str[7] == '#')
		{
			Servo_Info.pre_cmd[0] = '{';
			Servo_Info.pre_cmd[len - 2] = '}';
		}
		Servo_Info.pre_cmd[PRE_CMD_SIZE] = FLAG_VERIFY;
		if(Save_Servo_Info() == 0)
		{
			USART_Printf(USART_DEBUG,"@SET PRE_CMD OK!");
		}else
		{
			USART_Printf(USART_DEBUG, "E");
			return;
		}
		return;
	} // 保存普通动作组，例如 <G0000#000P1500T1000!>
	else if (str[0] == '<' && str[1] == 'G' && str[6] == '#')
	{
		u16 Group_index = 0;

		// 提取四位动作组编号
		for (u8 i = 2; i <= 5; i++)
		{
			if (str[i] < '0' || str[i] > '9')
			{
				USART_Printf(USART_DEBUG, "E");
				return;
			}
				
			Group_index = Group_index * 10 + (str[i] - '0');
		}

		u32 Group_addr = Group_index * ACTION_SIZE; // 每页256,按动作组编号进行存储
		u16 len = strlen((char *)str);

		// 检查指令长度和结束符
		if (len >= ACTION_SIZE || str[len - 1] != '>')
		{
			USART_Printf(USART_DEBUG, "E");
			return;
		}

		// 替换<>为{}.保证后续读取的时候直接执行
		str[0] = '{';
		str[len - 1] = '}';

		if (SPI_FLASH_WriteSector(Group_addr, str, len + 1) == 0)
		{
			USART_Printf(USART_DEBUG, "A");
		}
		else
		{
			USART_Printf(USART_DEBUG, "E");
		}
	}
}

/**
 * @brief 从 Flash 读取并打印指定范围内的动作组
 *
 * @param start 起始组
 * @param end 结束组
 */
static void Print_group(int start, int end)
{
	USART_Printf(USART_DEBUG, "start:%d end:%d\r\n", start, end);
	u8 buf[ACTION_SIZE];

	for (int i = start; i <= end; i++)
	{
		if (SPI_FLASH_Read((i * ACTION_SIZE), buf, ACTION_SIZE) < 0) // 判断是否读取成功
		{
			continue;
		}
		buf[ACTION_SIZE - 1] = '\0';
		USART_Printf(USART_DEBUG, "Group%d: %02X %02X\r\n", i, buf[0], buf[1]);
		if (buf[0] == '{' && buf[1] == 'G')
		{
			USART_SendString(USART_DEBUG, buf);
			USART_SendString(USART_DEBUG, "\r\n");
		}
	}
}

/**
 * @brief 查找动作组中最长的舵机运动时间
 *
 * @param str 动作组指令字符串
 * @return 最长运动时间（ms）
 */
uint16_t GetMaxTime(u8 *str)
{
	u16 max_time = 0;
	u16 temp_time = 0;
	u16 i = 0;
	while (str[i])
	{
		if (str[i] == 'T')
		{
			temp_time = 0;
			i++;

			while (str[i] && str[i] != '!')
			{
				temp_time = temp_time * 10 + (str[i] - '0');
				i++;
			}
			if (temp_time > max_time)
			{
				max_time = temp_time;
			}
		}
		else
		{
			i++;
		}
	}
	return max_time;
}

/**
 * @brief 读取并启动指定动作组，记录本组运动时间
 *
 * @param gid 动作组编号
 */
static void Do_group_once(int gid)
{
	u8 buf[ACTION_SIZE];
	if (SPI_FLASH_Read(gid * ACTION_SIZE, buf, ACTION_SIZE) < 0)
	{
		return;
	}
	buf[ACTION_SIZE - 1] = '\0';

	if (buf[0] == '{' && buf[1] == 'G')
	{
		Parse_action(buf);
		action_time = GetMaxTime(buf);
	}
}

/**
 * @brief 舵机命令解析函数
 *
 * @param cmd 命令
 *
 * 指令示例
 * @verbatim
 * $DRS!        测试通信
 * $DST!        停止全部舵机并退出动作组循环
 * $DST:2!      停止 2 号舵机，总线转发 #002PDST!
 * $RST!        重启单片机
 * $CGP:0-5!    查询第 0 至 5 组
 * $PTG:0-5!    读取并打印第 0 至 5 组，与 $CGP 共用查询逻辑
 * $DGS:2!      执行第 2 组一次
 * $DGT:0-2,3!  按 0、1、2 的顺序执行 3 轮
 * $DGT:2-0,3!  按 2、1、0 的顺序执行 3 轮
 * $DGT:0-2,0!  无限循环，发送 $DST! 停止
 * $DJR!        退出循环，全部舵机用 2000 ms 回中
 * $GETA!       请求应答 AAA
 * $BEEP!       蜂鸣器响一次
 * @endverbatim
 */
void Parse_cmd(u8 *cmd)
{
	
	if (strcmp((char *)cmd, "$DRS!") == 0) // 通信测试
	{
		USART_Printf(USART_DEBUG, "Communication test successful\r\n");
	}
	else if (strcmp((char *)cmd, "$DST!") == 0) // 所有舵机停止
	{
		// PWM舵机停止
		for (int index = 0; index < SERVO_NUM; index++)
		{
			Servo_MoveTo(index, 0, 0);
		}
		// 总线舵机停止
		USART_SendString(USART3, "#255PDST!");
		Group.run_status = 0;
		USART_Printf(USART_DEBUG, "All servo stop successful\r\n");
	}
	else if (cmd[0] == '$' && cmd[1] == 'D' && cmd[2] == 'S' && cmd[3] == 'T' && cmd[4] == ':' && cmd[6] == '!') // 某个舵机停止
	{
		u8 index;
		index = cmd[5] - '0';
		Servo_MoveTo(index, 0, 0);
		USART_Printf(USART3, "#%03dPDST!", index);
	}
	else if (strcmp((char *)cmd, "$RST!") == 0)	//单片机复位
	{
		USART_Printf(USART_DEBUG, "Reset successful\r\n");
		NVIC_SystemReset();
	}
	else if (strncmp((char *)cmd, "$CGP:", 5) == 0 || strncmp((char *)cmd, "$PTG:", 5) == 0) // 查询动作组
	{
		int start, end;
		int temp;
		if (sscanf((char *)cmd + 5, "%4d-%4d!", &start, &end) == 2) // 解包出查询动作组起始和结尾
		{
			if (start >= 0 && start < 10000 && end >= 0 && end < 10000)
			{
				if (start > end)
				{
					temp = start;
					start = end;
					end = temp;
				}
				Print_group(start, end);
				// USART_Printf(USART_DEBUG, "start:%d end:%d\r\n", start, end);
			}
		}
	}
	else if (strncmp((char *)cmd, "$DGS:", 5) == 0) // 解析动作组单次
	{
		int gid;
		char end;
		if (sscanf((char *)cmd, "$DGS:%d%c", &gid, &end) == 2)
		{
			if (gid >= 0 && gid < 10000 && end == '!')
			{
				Group.run_status = 0;	// 退出原有动作组循环,下一次旧循环动作组不执行
				Do_group_once(gid);
			}
		}
	}

	else if (strncmp((char *)cmd, "$DGT:", 5) == 0) // 解析循环动作组
	{
		int start, end, times;
		char ch;

		if (sscanf((char *)cmd, "$DGT:%4d-%4d,%4d%c", &start, &end, &times, &ch) == 4)
		{
			if (start >= 0 && start < 10000 && end >= 0 && end < 10000 && times >= 0 && ch == '!')
			{
				action_time = 0; 
				Group.start = start;
				Group.end = end;
				Group.times = times;

				Group.current = start;
				Group.remain = times;
				Group.run_status = 1;
			}
		}
	}
	else if (strcmp((char *)cmd, "$DJR!") == 0)
	{
		Group.run_status = 0;				   // 停止动作组循环
		Parse_action((u8 *)"#255P1500T2000!"); // 全部舵机回初始位置
	}
	else if (strcmp((char *)cmd, "$GETA!") == 0)
	{
		USART_Printf(USART_DEBUG, "AAA");
	}
	else if (strcmp((char *)cmd, "$BEEP!") == 0)
	{
		BEEP_ON_Times(1, 100);
	}
}

// 主循环反复调用，每次最多启动一个动作组
void Loop_action(void)
{
	static u32 last_time = 0; // 上一次启动动作组

	if (Group.run_status == 0) // 空闲时直接返回
	{
		return;
	}

	// 上一组的运动时间已到，才处理下一步
	if (millis() - last_time >= action_time)
	{
		last_time = millis();

		// 最后一组发出时剩余次数已减为 0，等它的运动时间到再结束
		if (Group.times != 0 && Group.remain == 0)
		{
			Group.run_status = 0;
			USART_Printf(USART_DEBUG, "@GroupDone");
			return;
		}
		// 启动当前组，随后更新下一次要执行的组号
		Do_group_once(Group.current);
		if (Group.current == Group.end)
		{
			// 本轮最后一组已发出，回到起始组
			Group.current = Group.start;
			if (Group.times != 0)
			{
				// 每发完一轮减一次
				Group.remain--;
			}
		}
		else if (Group.start < Group.end)
		{
			Group.current++; // 正向执行
		}
		else
		{
			Group.current--; // 反向执行
		}
	}
}


// /**
//  * @brief 开机舵机自检
//  */
// void Servo_SelfTest(void)
// {
//     u8 i;
//     u8 cmd[32];
    
//     // 全部舵机回中
//     Parse_action((u8 *)"#255P1500T1000!");
//     Delay_ms(1100);

//     // 逐个舵机自检
//     for (i = 0; i < 6; i++)
//     {
//         // 小幅摆动
//        	sprintf((char *)cmd, "#%03dP1600T0500!", i);
//         Parse_action(cmd);
//         Delay_ms(350);

//         // 回到中位
//         sprintf((char *)cmd, "#%03dP1500T0500!", i);
//         Parse_action(cmd);
//         Delay_ms(350);
//     }

//     APP_Setup_start();
// }
