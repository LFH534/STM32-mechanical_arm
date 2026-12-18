#include "main.h"

#define SERVO_INFO_ADDR (0x800000 - SECTORSIZE) // 最后一个扇区起始地址

/*内部调用函数*/

static int16_t Save_Servo_Info(void);
static int16_t Read_Servo_Info(void);
static void Print_group(int start, int end);
static void Do_group_once(int gid);
static uint16_t GetMaxTime(u8 *str);

Servo_Info_t Servo_Info;

static u32 action_time = 0;

typedef struct
{
	int start;
	int end;
	int times;
	int current;
	int remain;
	u8 run_status;
} Group_t;

static Group_t Group;

void Send_action(u8 *str)
{
	USART1_Get_OK = 1;
	USART_SendString(USART3, str);
	USART1_Get_OK = 0;
}

/**
 * @brief 解析类似#000P1500T1500!指令
 * 1.判断是否为配置偏移量
 * 2.判断是否原地停止执行
 * 3.舵机正常执行
 * @param USARTx_Receive_buf 串口1接收数据
 */
void Parse_action(u8 *USARTx_Receive_buf)
{
	Send_action(USARTx_Receive_buf);
	u16 index, time = 0, i = 0;
	int diff;			// 偏移量
	int USART_Recv_len; // 串口接收数据长度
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
			// 舵机位置移动到新的偏差值位置,先去掉旧偏差再加上新偏差
			pwm = Servo[index].current = Servo[index].current - Servo_Info.diff[index] + diff;

			if (pwm > 2490)
				pwm = 2490;
			else if (pwm < 510)
				pwm = 510;

			// 将偏差值保存到结构体
			Servo_Info.diff[index] = diff;
			Servo_MoveTo(index, pwm, 0);
			// 把Servo_Info参数存储到flash闪存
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
				printf("index:%d pwm:%f time:%d\r\n", index, pwm, time);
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
 * @return int16_t 0成功 -1失败
 */
static int16_t Save_Servo_Info(void)
{
	Servo_Info.flag = FLAG_VERIFY; // 校验标志
	int16_t Recv = SPI_FLASH_WriteSector(SERVO_INFO_ADDR, (u8 *)&Servo_Info, sizeof(Servo_Info));
	if (Recv < 0)
	{
		return -1;
	}
	USART_Printf(USART_DEBUG,"Save servo info success\r\n");
	return 0;
}

/**
 * @brief 读机械臂配置,并校验
 *
 * @return int16_t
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
 * @brief 机械臂参数初始化
 *
 * @return 成功0 失败-1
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
		Parse_action(Servo_Info.pre_cmd);
	}
	

	return 0;
}

/**
 * @brief
 *
 * @param str
 */
void Save_action(u8 *str)
{
	// 清除开机预存命令	<$!>
	if (str[0] == '<' && str[1] == '$' && str[2] == '!' && str[3] == '>')
	{
		memset(&Servo_Info.pre_cmd[PRE_CMD_SIZE], 0, sizeof(Servo_Info.pre_cmd[PRE_CMD_SIZE]));
		Save_Servo_Info();
		return;
	} // 设置开机预存命令 		//<$G0000#000P1500T1500!>
	else if (str[0] == '<' && str[1] == '$' && str[2] == 'G')
	{

		// 长度判断,预留\0
		int len = strlen((char *)str);
		if (len >= PRE_CMD_SIZE)
		{
			return;
		}
		// 先清空预存命令数组
		memset(&Servo_Info.pre_cmd, 0, sizeof(Servo_Info.pre_cmd));

		// // 去掉<>并复制到预存命令数组
		memcpy(Servo_Info.pre_cmd, str+1, len-1);
		
		Servo_Info.pre_cmd[0] = '{';
		Servo_Info.pre_cmd[len-2] = '}';
		Servo_Info.pre_cmd[PRE_CMD_SIZE] = FLAG_VERIFY;
		Save_Servo_Info();
		return;
	} // 保存0号动作组	<G0000#000P1500T1000!>
	else if (str[0] == '<' && str[1] == 'G' && str[6] == '#')
	{
		u16 Group_index = 0;

		// 提取四位动作组编号
		for (u8 i = 2; i <= 5; i++)
		{
			if (str[i] < '0' || str[i] > '9')
				return;

			Group_index = Group_index * 10 + (str[i] - '0');
		}

		u32 Group_addr = Group_index * ACTION_SIZE; // 每页256,按动作组编号进行存储
		u16 len = strlen((char *)str);

		// 判断是否超过也大小并增加命令判断
		if (len >= ACTION_SIZE || str[len - 1] != '>')
		{
			return;
		}
		// 替换<>为{}.保证后续读取的时候直接执行
		str[0] = '{';
		str[len - 1] = '}';

		if (SPI_FLASH_WriteSector(Group_addr, str, len + 1) == 0)
		{
			USART_Printf(USART_DEBUG, "Servo group save in flash success\r\n");
		}
	}
}

/**
 * @brief 从flash闪存读取并打印动作组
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
		USART_Printf(USART_DEBUG, "Group%d: %02X %02X\r\n",i, buf[0], buf[1]);
		if (buf[0] == '{' && buf[1] == 'G')
		{
			USART_SendString(USART_DEBUG, buf);
			USART_SendString(USART_DEBUG, "\r\n");
		}
	}
}

/**
 * @brief 获取动作组执行最大时间
 *
 * @param str
 * @return 最大执行时间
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
 * @brief 打印单个动作组
 *
 * @param gid 组id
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
	else if (strcmp((char *)cmd, "$RST!") == 0)
	{
		USART_Printf(USART_DEBUG, "Reset successful\r\n");
		NVIC_SystemReset();
	}
	else if (strncmp((char *)cmd, "$CGP:", 5) == 0 ||  strncmp((char *)cmd, "$PTG:", 5) == 0) // 查询动作组
	{
		int start, end;
		int temp;
		if (sscanf((char *)cmd+5, "%4d-%4d!", &start, &end) == 2) // 解包出查询动作组起始和结尾
		{
			if (start >= 0 && start < 10000 &&
				end >= 0 && end < 10000)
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
		Parse_action((u8 *)"#255P1500T2000!"); // 全部舵机回中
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

void Loop_action(void)
{
	static u32 last_time = 0;

	if (Group.run_status == 0)
	{
		return;
	}

	if (millis() - last_time >= action_time)
	{
		last_time = millis();

		if (Group.times != 0 && Group.remain == 0)
		{
			Group.run_status = 0;
			USART_Printf(USART_DEBUG,"@GroupDone\r\n");
			return;
		}
		Do_group_once(Group.current);
		if (Group.current == Group.end)
		{
			Group.current = Group.start;
			if (Group.times != 0)
			{
				Group.remain--;
			}
		}
		else if (Group.start < Group.end)
		{
			Group.current++;
		}
		else
		{
			Group.current--;
		}
	}
}

