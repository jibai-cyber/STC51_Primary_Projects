#include <INTRINS.h>
#include <REGX52.H>
#include <string.h>
#include "LCD1602.h"
#include "Delay.h"
#include "DHT11.h"
#include "MatrixKey.h"
#include "UART.h"
#include "Buzzer.h"
#include "Timer0.h"
#include "IR.h"
#include "Int0.h"
/*
*开机后会有几个状态
*RH代表湿度
*C表示摄氏度
*TZ和RZ分别是温湿度的上限（没设置下限，感觉不太实用，而且一般很难到下限
*红外遥控器控制开关和静音，若静音则不会报警，但是会继续监测温湿度，LCD会显示'M'，关机状态下有呼吸灯慢闪，LCD显示OFF
*因为部分引脚有占用，所以用矩阵键盘的第二列来调整TZ和RZ的值。   RZ范围：0~99  TZ范围：0~55
*温度到达一定范围风扇会自行转动，一共四个挡位，LCD的"Spd"会显示速度
*若超过TZ和RZ，蓝牙会通过串口不断发出警报（用遥控关机后不会）并提示有哪些超标
*向蓝牙发送"call",则可通过串口接收到温湿度数据
*/
sbit Motor = P1^0;
sbit LED = P2^0;
#define uchar unsigned char
#define uint unsigned int
uchar rec_dat[15],RH,TH,RZ=80,TZ=30,flagR=0,flagT=0,keynum=0,mode=20,Command,cnt=1,flag=1,cnt1=0,flagn=1,flags=0;

void main()
{
	uchar i,Time;
	Delay(1500);    //DHT11上电后要等待1S以越过不稳定状态在此期间不能发送任何指令
	UART_Init();
   LCD_Init();   //lcd1602初始化
	IR_Init();
	//Timer0_Init();
	Motor = 0;
	LCD_ShowString(1,15,"ON");
   while(1)
   {   
		 keynum = MatrixKey();
		 Motor = 0;
		 
		 if(IR_GetDataFlag())
		 {
				Command=IR_GetCommand();		//获取遥控器命令码
				if(Command==IR_POWER)
				{
					cnt++;
					cnt%=2;	//始终在01状态
					if(cnt)
					{
						UART_Sendstring("ON!");
						LCD_ShowString(1,14,"   ");
						LCD_ShowString(1,15,"ON");
						flag = 1;
					}
					else
					{
						UART_Sendstring("OFF!");
						LCD_ShowString(1,14,"OFF");
						flag = 0;
					}
				}
				
				
				if(Command==IR_MUTE)
				{
					cnt1++;
					cnt1%=2;	//始终在01状态
					if(cnt1)
					{
						flagn = 0;
						UART_Sendstring("Mute!");
						LCD_ShowChar(1,11,'M');
					}
						
					else
					{
						flagn = 1;
						LCD_ShowChar(1,11,' ');
					}
				}
				
		 }
		 if(flag)
		 {
				switch(keynum)	//独立按键会有引脚冲突(P3)
			{
				case 2:
					if(RZ==0) RZ = 99;
					else RZ--;
					break;
				case 6:
					if(RZ==99) RZ = 0;
					else RZ++;
					break;
				case 10:
					if(TZ==0) TZ = 55;
					else TZ--;
					break;
				case 14:
					if(TZ==55) TZ = 0;
					else TZ++;
					break;
			}
			 
			 LCD_ShowString(2,1,"RZ    TZ");
			 LCD_ShowNum(2,3,RZ,2);
			 LCD_ShowNum(2,9,TZ,2);
			
				DHT11_receive(&RH,&TH);
				if(flags)
				{
					flags = 0;
					UART_Sendstring("RH:");
					UART_SendByte('0'+(RH/10));
					UART_SendByte('0'+(RH%10));
					UART_Sendstring(" TH:");
					UART_SendByte('0'+(TH/10));
					UART_SendByte('0'+(TH%10));
				}
			
				
					rec_dat[0]='0'+(RH/10);
					rec_dat[1]='0'+(RH%10);
					rec_dat[2]='R';
					rec_dat[3]='H';
					rec_dat[4]=' ';
					rec_dat[5]=' ';
					rec_dat[6]='0'+(TH/10);
					rec_dat[7]='0'+(TH%10);
					rec_dat[8]='C';
				 LCD_ShowString(1,1,rec_dat); 
			
	//		Counter++;
	//		Counter%=100;	//计数值变化范围限制在0~99
			
			
			 if(RH>=RZ)
				 flagR = 1;
			 if(TH>=TZ)
				 flagT = 1;
			 
			 if(TH>=16 && TH<20)
				 mode = 1;
			 else if(TH>=20 && TH<25)
				 mode = 2;
			 else if(TH>=25)
				 mode = 3;
			 else mode = 0;
			 
			 switch(mode)
			{
				case 0:
					LCD_ShowString(2,12,"Spd:");
					LCD_ShowNum(2,16,mode,1);
					Motor = 0;
					break;
				case 1:
					LCD_ShowString(2,12,"Spd:");
					LCD_ShowNum(2,16,mode,1);
					Motor = 1;
					Delay(100);
					Motor = 0;
				//Delay(10);	//不用Delay，实测占空比够用
					break;
				case 2:
					LCD_ShowString(2,12,"Spd:");
					LCD_ShowNum(2,16,mode,1);
					Motor = 1;
					Delay(300);
					Motor = 0;
					break;
				case 3:
					LCD_ShowString(2,12,"Spd:");
					LCD_ShowNum(2,16,mode,1);
					Motor = 1;
					Delay(600);
					Motor = 0;
					break;
			}
			
	//		if(Counter<Compare)	//计数值小于比较值
	//		{
	//			Motor=1;		//输出1
	//		}
	//		else				//计数值大于比较值
	//		{
	//			Motor=0;		//输出0
	//		}
			 switch(flagR+flagT)
			{
				case 1:
					if(flagR==1)
					{
						flagR = 0;
						UART_Sendstring("RH exceed!");
					}
					else if(flagT==1)
					{
						flagT = 0;
						UART_Sendstring("RT exceed!");
					}
					if(flagn)
						for(i=0;i<3;i++)
						{
							Buzzer_Time(300);
							Delay(5);
						}
					break;
				case 2:
					flagR = 0;
					flagT = 0;
					UART_Sendstring("ALL exceed!");
					if(flagn)
						Buzzer_Time(2000);
					break;
				default:
					break;
			}
		 }
		 
		 else
		 {
			 for(Time=0;Time<100;Time++)		//改变亮灭时间，由暗到亮
			{
				for(i=0;i<20;i++)			//计次延时
				{
					LED=0;					//LED亮
					Delay1(Time);			//延时Time
					LED=1;					//LED灭
					Delay1(100-Time);		//延时100-Time
					
					if(IR_GetDataFlag())
				 {
						Command=IR_GetCommand();		//获取遥控器命令码
						if(Command==IR_POWER)
						{
							cnt++;
							cnt%=2;	//始终在01状态
						}
						if(cnt)
						{
							UART_Sendstring("ON!");
							LCD_ShowString(1,14,"   ");
							LCD_ShowString(1,15,"ON");
							flag = 1;
						}
						else
						{
							UART_Sendstring("OFF!");
							LCD_ShowString(1,14,"OFF");
							flag = 0;
						}
						
						goto out;
					}
				}
			}
			for(Time=100;Time>0;Time--)		//改变亮灭时间，由亮到暗
			{
				for(i=0;i<20;i++)			//计次延时
				{
					LED=0;					//LED亮
					Delay1(Time);			//延时Time
					LED=1;					//LED灭
					Delay1(100-Time);		//延时100-Time
					if(IR_GetDataFlag())
				 {
						Command=IR_GetCommand();		//获取遥控器命令码
						if(Command==IR_POWER)
						{
							cnt++;
							cnt%=2;	//始终在01状态
						}
						if(cnt)
						{
							UART_Sendstring("ON!");
							LCD_ShowString(1,14,"   ");
							LCD_ShowString(1,15,"ON");
							flag = 1;
						}
						else
						{
							UART_Sendstring("OFF!");
							LCD_ShowString(1,14,"OFF");
							flag = 0;
						}
						
						goto out;
				 }
				}
			}
		 }
		 out: ;
   }
}

void UART_Routine() interrupt 4	//好像和LCD的显示二进制数字函数不能共存
{
	unsigned char bytedata = '\0';
	static unsigned char str[32] = {'\0'},str1[5] = "call";
	if(RI==1)
	{
		bytedata = SBUF;
		if(bytedata != '\n')
		{
			strncat(str,&bytedata,1);
				if(strcmp(str,str1)==0)
				{
					flags=1;
					cnt = 0;
				}
		}
		
			
		
		else
		{
			memset(str,'\0',sizeof(str));
		}
		RI=0;
	}
}
//void Timer0_Routine() interrupt 1
//{
//	TL0 = 0x9C;		//设置定时初值
//	TH0 = 0xFF;		//设置定时初值
//	Counter++;
//	Counter%=100;	//计数值变化范围限制在0~99
//	if(Counter<Compare)	//计数值小于比较值
//	{
//		Motor=1;		//输出1
//	}
//	else				//计数值大于比较值
//	{
//		Motor=0;		//输出0
//	}
//}
