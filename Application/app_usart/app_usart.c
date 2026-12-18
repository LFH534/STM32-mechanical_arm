#include "main.h"
#include <ctype.h>

void APP_USART_Init(void)
{
    USART1_Init(115200);
    USART3_Init(115200);
    USART_Printf(USART_DEBUG, "USART1,3_Init Success \r\n");
}

void APP_USART_Run(void)
{
    if (USART1_Get_OK == 1)
    {
        switch (USART1_md)
        {
        case MODE_CMD:
            USART_Printf(USART_DEBUG, "MODE_CMD\r\n");
            Parse_cmd(USART1_Receive_buf);
            break;
        case MODE_SINGLE:
            //USART_Printf(USART_DEBUG, "BUF:%s\r\n", USART1_Receive_buf);
            Parse_action(USART1_Receive_buf);
            break;
        case MODE_MULTI:
            USART_Printf(USART_DEBUG, "MODE_MULTI\r\n");
            Parse_action(USART1_Receive_buf);
            break;
        case MODE_SAVE:
            USART_Printf(USART_DEBUG, "MODE_SAVE\r\n");
            Save_action(USART1_Receive_buf);
            break;
        default:
            break;
        }
        USART1_Get_OK = 0;
        USART1_md = MODE_CMD;
    }

    if (USART3_Get_OK == 1)
    {
        USART_Printf(USART_DEBUG,"%s\r\n",USART3_Receive_buf);
        USART3_Get_OK = 0;
    }
}

// static void Parse_action(u8 *str)
// {
//     Send_action(str);

//     u16 index, pwm, time = 0,i = 0;
//      while (str[i])
//      {
//          if (str[i] == '#')
//          {
//              index = 0;
//              i++;
//              while (str[i] && str[i] != 'P')
//              {
//                  index = index * 10 + str[i] - '0';
//                  i++;
//              }
//          }
//          else if (str[i] == 'P')
//          {
//              pwm = 0;
//              i++;
//              while (str[i] && str[i] != 'T')
//              {
//                  pwm = pwm * 10 + str[i] - '0';
//                  i++;
//              }
//          }
//          else if (str[i] == 'T')
//          {
//              time = 0;
//              i++;
//              while (str[i] && str[i] != '!')
//              {
//                  time = time * 10 + str[i] - '0';
//                  i++;
//              }
//              printf("index:%d pwm:%d time:%d\r\n", index, pwm, time);
//              if (index == 255)
//              {
//                  for (index = 0; index < SERVO_NUM; index++)
//                  {
//                      Servo_MoveTo(index, pwm, time);
//                  }
//              }
//              else
//              {
//                  Servo_MoveTo(index, pwm, time);
//              }
//          }
//          else
//          {
//              i++;
//          }
//      }
// }
