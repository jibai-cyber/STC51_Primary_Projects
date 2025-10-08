#include <REGX52.H>
#include <string.h>
#include "LCD1602.h"
#include "DS1302.h"
#include "Key.h"
#include "Timer0.h"
#include "Delay.h"
#include "UART.h"
#include "XPT2046.h"
/*
*一共三种模式，k1切换，短按k1选择下一个模式，长按k1选择上一个模式
*模式0：普通时钟，可通过时间和亮度判断白天黑夜（若是灯光暗但时间在白天还是会显示'B'，若是灯光亮但是在夜里还是会显示'B'
*模式1：调节时钟，所选单位慢闪，k2选择，k3加，k4减
*模式2：音乐模式，短按k2换下一首歌，长按k2换上一首，按k3从头播放，短按k4确认预览播放5s，长按k4整首播放，期间k4变成暂停和开始键，按一次暂停，再按一次继续播放。（这里切换音乐后即设定了闹铃的音乐）
*闹钟设定：向串口发送“xx:xx:xx”即为定时，闹铃在设定时间播放，可按下k4键静音
*CO2检测：开始时因传感器原因测量值偏差较大，需要一定时间初始化。向串口发送“call”会有两种情况，第一种是还未初始化，串口会提醒你需要等待，第二种是串口自动发送了“Ready!”，此后发送call便会返回CO2的值
*/
sbit Buzzer=P2^5;
#define SPEED	500
//音符与索引对应表，P：休止符，L：低音，M：中音，H：高音，下划线：升半音符号#
#define P	0
#define L1	1
#define L1_	2
#define L2	3
#define L2_	4
#define L3	5
#define L4	6
#define L4_	7
#define L5	8
#define L5_	9
#define L6	10
#define L6_	11
#define L7	12
#define M1	13
#define M1_	14
#define M2	15
#define M2_	16
#define M3	17
#define M4	18
#define M4_	19
#define M5	20
#define M5_	21
#define M6	22
#define M6_	23
#define M7	24
#define H1	25
#define H1_	26
#define H2	27
#define H2_	28
#define H3	29
#define H4	30
#define H4_	31
#define H5	32
#define H5_	33
#define H6	34
#define H6_	35
#define H7	36
unsigned char str[10] = {'\0'},KeyNum,MODE,cntp,flag_long1,flag_music_on,flag_show=1,flag1,flag2,flags1,TimeSetSelect,TimeSetFlashFlag,FreqSelect,MusicSelect,clock_h=0,clock_m=0,clock_s=0,flags=0,music_on=0,music_kind=1,clear,flag_long;
unsigned int ADValue;
//索引与频率对照表，加code用flash存储!（存三首歌好像有点存不下，只有小星星放出来了，其它会跑调，但删掉小星星之后就可以
unsigned int code FreqTable[]={
	0,
	63628,63731,63835,63928,64021,64103,64185,64260,64331,64400,64463,64528,
	64580,64633,64684,64732,64777,64820,64860,64898,64934,64968,65000,65030,
	65058,65085,65110,65134,65157,65178,65198,65217,65235,65252,65268,65283,
};
unsigned char code Music1[]={
	//音符,时值,
	
	//1
	P,	4,
	P,	4,
	P,	4,
	M6,	2,
	M7,	2,
	
	H1,	4+2,
	M7,	2,
	H1,	4,
	H3,	4,
	
	M7,	4+4+4,
	M3,	2,
	M3,	2,
	
	//2
	M6,	4+2,
	M5,	2,
	M6, 4,
	H1,	4,
	
	M5,	4+4+4,
	M3,	4,
	
	M4,	4+2,
	M3,	2,
	M4,	4,
	H1,	4,
	
	//3
	M3,	4+4,
	P,	2,
	H1,	2,
	H1,	2,
	H1,	2,
	
	M7,	4+2,
	M4_,2,
	M4_,4,
	M7,	4,
	
	M7,	8,
	P,	4,
	M6,	2,
	M7,	2,
	
	//4
	H1,	4+2,
	M7,	2,
	H1,	4,
	H3,	4,
	
	M7,	4+4+4,
	M3,	2,
	M3,	2,
	
	M6,	4+2,
	M5,	2,
	M6, 4,
	H1,	4,
	
	//5
	M5,	4+4+4,
	M2,	2,
	M3,	2,
	
	M4,	4,
	H1,	2,
	M7,	2+2,
	H1,	2+4,
	
	H2,	2,
	H2,	2,
	H3,	2,
	H1,	2+4+4,
	
//	//6
//	H1,	2,
//	M7,	2,
//	M6,	2,
//	M6,	2,
//	M7,	4,
//	M5_,4,
//	
//	
//	M6,	4+4+4,
//	H1,	2,
//	H2,	2,
//	
//	H3,	4+2,
//	H2,	2,
//	H3,	4,
//	H5,	4,
//	
//	//7
//	H2,	4+4+4,
//	M5,	2,
//	M5,	2,
//	
//	H1,	4+2,
//	M7,	2,
//	H1,	4,
//	H3,	4,
//	
//	H3,	4+4+4+4,
//	
//	//8
//	M6,	2,
//	M7,	2,
//	H1,	4,
//	M7,	4,
//	H2,	2,
//	H2,	2,
//	
//	H1,	4+2,
//	M5,	2+4+4,
//	
//	H4,	4,
//	H3,	4,
//	H3,	4,
//	H1,	4,
//	
//	//9
//	H3,	4+4+4,
//	H3,	4,
//	
//	H6,	4+4,
//	H5,	4,
//	H5,	4,
//	
//	H3,	2,
//	H2,	2,
//	H1,	4+4,
//	P,	2,
//	H1,	2,
//	
//	//10
//	H2,	4,
//	H1,	2,
//	H2,	2,
//	H2,	4,
//	H5,	4,
//	
//	H3,	4+4+4,
//	H3,	4,
//	
//	H6,	4+4,
//	H5,	4+4,
//	
//	//11
//	H3,	2,
//	H2,	2,
//	H1,	4+4,
//	P,	2,
//	H1,	2,
//	
//	H2,	4,
//	H1,	2,
//	H2,	2+4,
//	M7,	4,
//	
//	M6,	4+4+4,
//	P,	4,
	
	0xFF	//终止标志
};

unsigned char code Music2[]={
	//音符,时值,
	
	//1
	P,	4,
	P,	1,
	M2,	1,
	M1,	1,
	M6,	1,
	
	M1,	2,
	M1,	1,
	L6,	1,
	M1,	2,
	M1,	1,
	L6,	1,
	
	
	//2
	M1,	1,
	L6,	1,
	L5, 2,
	P,	1,
	
	M2,	1,
	M1,	1,
	
	L6,	1,
	M1,	2,
	M1,	1,
	L6,	1,
	
	M1,	2,
	M1,	1,
	L6,	1,
	M1,	2,
	M1,	1,
	
	M2,1,
	M3,1,
	M2,1,
	M1,1,
	M1,2,
	
//	M7,	8,
//	P,	4,
//	M6,	2,
//	M7,	2,
	
//	//4
//	H1,	4+2,
//	M7,	2,
//	H1,	4,
//	H3,	4,
//	
//	M7,	4+4+4,
//	M3,	2,
//	M3,	2,
//	
//	M6,	4+2,
//	M5,	2,
//	M6, 4,
//	H1,	4,
	
//	//5
//	M5,	4+4+4,
//	M2,	2,
//	M3,	2,
//	
//	M4,	4,
//	H1,	2,
//	M7,	2+2,
//	H1,	2+4,
//	
//	H2,	2,
//	H2,	2,
//	H3,	2,
//	H1,	2+4+4,
//	
//	//6
//	H1,	2,
//	M7,	2,
//	M6,	2,
//	M6,	2,
//	M7,	4,
//	M5_,4,
//	
//	
//	M6,	4+4+4,
//	H1,	2,
//	H2,	2,
//	
//	H3,	4+2,
//	H2,	2,
//	H3,	4,
//	H5,	4,
//	
//	//7
//	H2,	4+4+4,
//	M5,	2,
//	M5,	2,
//	
//	H1,	4+2,
//	M7,	2,
//	H1,	4,
//	H3,	4,
//	
//	H3,	4+4+4+4,
//	
//	//8
//	M6,	2,
//	M7,	2,
//	H1,	4,
//	M7,	4,
//	H2,	2,
//	H2,	2,
//	
//	H1,	4+2,
//	M5,	2+4+4,
//	
//	H4,	4,
//	H3,	4,
//	H3,	4,
//	H1,	4,
//	
//	//9
//	H3,	4+4+4,
//	H3,	4,
//	
//	H6,	4+4,
//	H5,	4,
//	H5,	4,
//	
//	H3,	2,
//	H2,	2,
//	H1,	4+4,
//	P,	2,
//	H1,	2,
//	
//	//10
//	H2,	4,
//	H1,	2,
//	H2,	2,
//	H2,	4,
//	H5,	4,
//	
//	H3,	4+4+4,
//	H3,	4,
//	
//	H6,	4+4,
//	H5,	4+4,
//	
//	//11
//	H3,	2,
//	H2,	2,
//	H1,	4+4,
//	P,	2,
//	H1,	2,
//	
//	H2,	4,
//	H1,	2,
//	H2,	2+4,
//	M7,	4,
//	
//	M6,	4+4+4,
//	P,	4,
	
	0xFF	//终止标志
};

unsigned char code Music3[]={
	//音符,时值,
	M1,4,
	M1,4,
	M5,4,
	M5,4,
	
	M6,4,
	M6,4,
	M5,8,
	
	M4,4,
	M4,4,
	M3,4,
	M3,4,
	
	M2,4,
	M2,4,
	M1,8,
	
	M5,4,
	M5,4,
	M4,4,
	M4,4,
	
	M3,4,
	M3,4,
	M2,8,
	
	M5,4,
	M5,4,
	M4,4,
	M4,4,
	
	M3,4,
	M3,4,
	M2,8,
	
	M1,4,
	M1,4,
	M5,4,
	M5,4,
	
	M6,4,
	M6,4,
	M5,8,
	
	M4,4,
	M4,4,
	M3,4,
	M3,4,
	
	M2,4,
	M2,4,
	M1,8,
	0xFF	//终止标志
};
void TimeShow(void)//时间显示功能
{
	if(clear)
	{
		clear = 0;
		LCD_ShowString(1,1,"  -  -  ");//静态字符初始化显示
		LCD_ShowString(2,1,"  :  :  ");
	}
	DS1302_ReadTime();//读取时间
	LCD_ShowNum(1,1,DS1302_Time[0],2);//显示年
	LCD_ShowNum(1,4,DS1302_Time[1],2);//显示月
	LCD_ShowNum(1,7,DS1302_Time[2],2);//显示日
	LCD_ShowNum(2,1,DS1302_Time[3],2);//显示时
	LCD_ShowNum(2,4,DS1302_Time[4],2);//显示分
	LCD_ShowNum(2,7,DS1302_Time[5],2);//显示秒
}

void TimeSet(void)//时间设置功能
{
	if(KeyNum==2)//按键2按下
	{
		TimeSetSelect++;//设置选择位加1
		TimeSetSelect%=6;//越界清零
	}
	if(KeyNum==3)//按键3按下
	{
		DS1302_Time[TimeSetSelect]++;//时间设置位数值加1
		if(DS1302_Time[0]>99){DS1302_Time[0]=0;}//年越界判断
		if(DS1302_Time[1]>12){DS1302_Time[1]=1;}//月越界判断
		if( DS1302_Time[1]==1 || DS1302_Time[1]==3 || DS1302_Time[1]==5 || DS1302_Time[1]==7 || 
			DS1302_Time[1]==8 || DS1302_Time[1]==10 || DS1302_Time[1]==12)//日越界判断
		{
			if(DS1302_Time[2]>31){DS1302_Time[2]=1;}//大月
		}
		else if(DS1302_Time[1]==4 || DS1302_Time[1]==6 || DS1302_Time[1]==9 || DS1302_Time[1]==11)
		{
			if(DS1302_Time[2]>30){DS1302_Time[2]=1;}//小月
		}
		else if(DS1302_Time[1]==2)
		{
			if(DS1302_Time[0]%4==0)
			{
				if(DS1302_Time[2]>29){DS1302_Time[2]=1;}//闰年2月
			}
			else
			{
				if(DS1302_Time[2]>28){DS1302_Time[2]=1;}//平年2月
			}
		}
		if(DS1302_Time[3]>23){DS1302_Time[3]=0;}//时越界判断
		if(DS1302_Time[4]>59){DS1302_Time[4]=0;}//分越界判断
		if(DS1302_Time[5]>59){DS1302_Time[5]=0;}//秒越界判断
	}
	if(KeyNum==4)//按键3按下
	{
		DS1302_Time[TimeSetSelect]--;//时间设置位数值减1
		if(DS1302_Time[0]<0){DS1302_Time[0]=99;}//年越界判断
		if(DS1302_Time[1]<1){DS1302_Time[1]=12;}//月越界判断
		if( DS1302_Time[1]==1 || DS1302_Time[1]==3 || DS1302_Time[1]==5 || DS1302_Time[1]==7 || 
			DS1302_Time[1]==8 || DS1302_Time[1]==10 || DS1302_Time[1]==12)//日越界判断
		{
			if(DS1302_Time[2]<1){DS1302_Time[2]=31;}//大月
			if(DS1302_Time[2]>31){DS1302_Time[2]=1;}
		}
		else if(DS1302_Time[1]==4 || DS1302_Time[1]==6 || DS1302_Time[1]==9 || DS1302_Time[1]==11)
		{
			if(DS1302_Time[2]<1){DS1302_Time[2]=30;}//小月
			if(DS1302_Time[2]>30){DS1302_Time[2]=1;}
		}
		else if(DS1302_Time[1]==2)
		{
			if(DS1302_Time[0]%4==0)
			{
				if(DS1302_Time[2]<1){DS1302_Time[2]=29;}//闰年2月
				if(DS1302_Time[2]>29){DS1302_Time[2]=1;}
			}
			else
			{
				if(DS1302_Time[2]<1){DS1302_Time[2]=28;}//平年2月
				if(DS1302_Time[2]>28){DS1302_Time[2]=1;}
			}
		}
		if(DS1302_Time[3]<0){DS1302_Time[3]=23;}//时越界判断
		if(DS1302_Time[4]<0){DS1302_Time[4]=59;}//分越界判断
		if(DS1302_Time[5]<0){DS1302_Time[5]=59;}//秒越界判断
	}
	//更新显示，根据TimeSetSelect和TimeSetFlashFlag判断可完成闪烁功能
	if(TimeSetSelect==0 && TimeSetFlashFlag==1){LCD_ShowString(1,1,"  ");}
	else {LCD_ShowNum(1,1,DS1302_Time[0],2);}
	if(TimeSetSelect==1 && TimeSetFlashFlag==1){LCD_ShowString(1,4,"  ");}
	else {LCD_ShowNum(1,4,DS1302_Time[1],2);}
	if(TimeSetSelect==2 && TimeSetFlashFlag==1){LCD_ShowString(1,7,"  ");}
	else {LCD_ShowNum(1,7,DS1302_Time[2],2);}
	if(TimeSetSelect==3 && TimeSetFlashFlag==1){LCD_ShowString(2,1,"  ");}
	else {LCD_ShowNum(2,1,DS1302_Time[3],2);}
	if(TimeSetSelect==4 && TimeSetFlashFlag==1){LCD_ShowString(2,4,"  ");}
	else {LCD_ShowNum(2,4,DS1302_Time[4],2);}
	if(TimeSetSelect==5 && TimeSetFlashFlag==1){LCD_ShowString(2,7,"  ");}
	else {LCD_ShowNum(2,7,DS1302_Time[5],2);}
}

void Music_mode()
{
	if(clear)
	{
		clear = 0;
		LCD_ShowString(1,1,"        ");
		LCD_ShowString(2,1,"                ");
		LCD_ShowString(1,1,"Music");
	}
	if(KeyNum==2)
	{
		flag2 = 0;		//按下k4以外的其它按键都要即使把flag2清0，否则之后可能无法切换预览模式
		if(flag_long1)
		{
			flag_long1 = 0;
			if(music_kind==1)		//等于1的时候按下就会变成3
			music_kind = 3;
			else music_kind--;
		}
		else
		{
			if(music_kind==3)		//等于3的时候按下就会变成1
				music_kind = 1;
			else music_kind++;
		}
}
	 if(KeyNum==3)
	{
		flag2 = 0;
		MusicSelect = 0;
	}
	
	if(KeyNum==4)		//确认键
	{
		cntp++;
		cntp%=2;
		if(cntp)
		{
			if(flag2)
				flag1 = 0;
			else flag1 = 1;		//开始计时的flag
				flag_music_on = 1;
		}
		else flag_music_on = 0;
	}
	
	if(flag_music_on)
		music_on = 1;
	else music_on = 0;
	LCD_ShowNum(1,6,music_kind,1);
}

void main()
{
	LCD_Init();
	UART_Init();
	DS1302_Init();
	Timer0Init();
	LCD_ShowString(1,1,"  -  -  ");//静态字符初始化显示
	LCD_ShowString(2,1,"  :  :  ");
	LCD_ShowString(1,11,"Mode");
	DS1302_SetTime();//设置时间
	
	while(1)
	{
		KeyNum=Key();//读取键码
		if(KeyNum==1)//按键1按下
		{
			MusicSelect = 0;	//从头播放
			music_on = 0;
			flag2 = 0;
			//flag_music_on = 1;
			clear=1;
			if(flag_long)	//若长按跳回上一个模式
			{
				flag_long = 0;
				if(MODE==0)
					MODE = 2;
				else MODE--;
			}
			else MODE++;	//若短按
			MODE%=3;
			
			if(MODE==1){TimeSetSelect=0;}//功能切换
			else if(MODE==0){DS1302_SetTime();}
		}
		
		
		LCD_ShowNum(1,15,MODE,1);	//显示模式
		
		switch(MODE)//根据不同的功能执行不同的函数
		{
			case 0:TimeShow();break;
			case 1:TimeSet();break;
			case 2:Music_mode();break;
		}
		
		ADValue=XPT2046_ReadAD(XPT2046_VBAT);	//读取AIN2，光敏电阻
		if(ADValue<=10 || DS1302_Time[3]>=18 || DS1302_Time[3]<=5) LCD_ShowChar(2,11,'B');
		else if(ADValue>=20 || (DS1302_Time[3]>5 && DS1302_Time[3]<18)) LCD_ShowChar(2,11,'W');
		
		ADValue=XPT2046_ReadAD(XPT2046_AUX);		//读取AIN0，CO2监测
		LCD_ShowNum(2,13,ADValue,3);
		if(ADValue<=80 && flag_show)
		{
			flag_show = 0;
			UART_Sendstring("Ready!");
		}

		if(flags1)
		{
			flags1 = 0;
			memset(str,'\0',sizeof(str));
			if(!flag_show)	//如果满足访问条件（上面满足时置0了，所以取反）
				{
					UART_Sendstring("CO2:");
					UART_SendByte('0'+(ADValue/10));
					UART_SendByte('0'+(ADValue%10));
					UART_SendByte('%');
				}
			else UART_Sendstring("Please wait!");
		}
		if(flags)
		{
			flags = 0;
			clock_h = (str[0]-'0')*10 + (str[1]-'0');
			clock_m = (str[2]-'0')*10 + (str[3]-'0');
			clock_s = (str[4]-'0')*10 + (str[5]-'0');
			memset(str,'\0',sizeof(str));
			UART_Sendstring("Time set!");
		}
		
				if(clock_h==DS1302_Time[3] && clock_m==DS1302_Time[4] && clock_s==DS1302_Time[5])	//如果到了闹钟设定时间
					music_on = 1;
				
				if(KeyNum==4 && MODE==0)
					music_on = 0;
				
				if(music_on)
					switch (music_kind)
				{
					case 1:
						if(Music1[MusicSelect]!=0xFF)	//如果不是停止标志位
						{
							FreqSelect=Music1[MusicSelect];	//选择音符对应的频率
							MusicSelect++;
							Delay(SPEED/4*Music1[MusicSelect]);	//选择音符对应的时值
							MusicSelect++;
							TR0=0;
							Delay(5);	//音符间短暂停顿
							TR0=1;
						}
						else	//如果是停止标志位
						{
							MusicSelect = 0;	//从头播放
							TR0 = 0;
							music_on = 0;		//关闭音乐
							break;
						}	
					case 2:
						if(Music2[MusicSelect]!=0xFF)	//如果不是停止标志位
						{
							FreqSelect=Music2[MusicSelect];	//选择音符对应的频率
							MusicSelect++;
							Delay(SPEED/4*Music2[MusicSelect]);	//选择音符对应的时值
							MusicSelect++;
							TR0=0;
							Delay(5);	//音符间短暂停顿
							TR0=1;
						}
						else	//如果是停止标志位
						{
							MusicSelect = 0;
							TR0 = 0;
							music_on = 0;		//关闭音乐
							break;
						}	
					case 3:
						if(Music3[MusicSelect]!=0xFF)	//如果不是停止标志位
						{
							FreqSelect=Music3[MusicSelect];	//选择音符对应的频率
							MusicSelect++;
							Delay(SPEED/4*Music3[MusicSelect]);	//选择音符对应的时值
							MusicSelect++;
							TR0=0;
							Delay(5);	//音符间短暂停顿
							TR0=1;
						}
						else	//如果是停止标志位
						{
							MusicSelect = 0;
							TR0 = 0;
							music_on = 0;		//关闭音乐
							break;
						}	
					default:
						break;
				}
				
			
	
	}
}

void Timer0_Routine() interrupt 1
{
	static unsigned int T0Count,T1Count,T2Count,T3Count,T4Count;	//进度条
	TL0 = 0x18;		//设置定时初值
	TH0 = 0xFC;		//设置定时初值
	
	if(MODE==1)
	{
		T0Count++;
		if(T0Count>=500)//每500ms进入一次
		{
			T0Count=0;
			TimeSetFlashFlag=!TimeSetFlashFlag;//闪烁标志位取反
		}
	}
	
	if(flag1)		//按下k4确认键且没有长按才开始计时
	{
		T1Count++;
		if(T1Count>=5000)
		{
			T1Count = 0;
			flag_music_on = 0;
		}
	}
	
	if(!P3_1)		//长按k1跳回上一个模式
	{
		T2Count++;
		if(T2Count>=1250)
		{
			T2Count = 0;
			flag_long = 1;
		}
	}
	
	if(!P3_0 && MODE==2)		//音乐模式下长按k2跳回上一个歌曲
	{
		T3Count++;
		if(T3Count>=1000)
		{
			T3Count = 0;
			flag_long1 = 1;
		}
	}
	
	if(!P3_3 && MODE==2)		//音乐模式下长按k2跳回上一个歌曲
	{
		T4Count++;
		if(T4Count>=1000)
		{
			T4Count = 0;
			flag2 = 1;
		}
	}
	
	if(FreqTable[FreqSelect] && music_on)	//如果不是休止符且允许播放音乐
	{
		/*取对应频率值的重装载值到定时器*/
		TL0 = FreqTable[FreqSelect]%256;		//设置定时初值
		TH0 = FreqTable[FreqSelect]/256;		//设置定时初值
		Buzzer=!Buzzer;	//翻转蜂鸣器IO口
	}
}

void UART_Routine() interrupt 4
{
	unsigned char bytedata = '\0';
	static unsigned char cnt=0,str1[5]="call";	//str数组长度不能只是6
	if(RI==1)
	{
		bytedata = SBUF;
		if(bytedata != '\n' && bytedata != ':')
		{
			strncat(str,&bytedata,1);
			cnt++;
			if(cnt==4 && strcmp(str,str1)==0)
				flags1 = 1;
			if(cnt==6)	//串口设定闹钟
				flags = 1;
		}
		else if(bytedata=='\n')
			cnt = 0;
		RI=0;
	}
}
