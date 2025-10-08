#include <REGX52.H>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "LCD1602.h"
#include "MatrixKey.h"
#include "Key.h"
#include "Delay.h"
/*
*默认为计算带括号的四则运算模式
*左上角3*3矩阵代表1~9，S13代表0
*K1~K4分别代表+,-,*,/
*S4，S8分别表示左右括号
*S14，S15分别为Backspace键和确认键
*S12，S16分别表示sqrt模式，pow模式。其中sqrt模式输入一个数字按下确认键即可运算出开平方根的结果，pow模式下需要输入两个数字，输入完第一个数字后按下K1代表逗号，再输入第二个数字，比如"a,b"代表a的b次方
*注意，不支持输入负数，但可以有int范围内的负数结果，所以注意输入顺序。比如"-9+11"应该写成"11-9"
*注意，内存限制，输入的单个数范围是0~255
*/
//受限于内存或是我的智商，代表*+-/这几个字符的ascii码不得使用，因为无法区分，有42，43，45，47。我本想着最好的办法是把hou这个后缀数组变成下面的结构体数组，再对数字和ascii码进行区分，但是内存有限不允许这么操作
//struct hou
//{
//	int shuzi;
//	char zifu;
//};
unsigned char zhong[16]='\0',hou[16]='\0',fu[10]='\0',num=0,keynum=0,keynum1=0,position=1,flag=0,flag1=0,flag2=1,flag3=0,flag4=1,flag5=0,left_pos=225,right_pos=225,temp,cnt;	//由于内存问题，num类型受限，单个数字不得超过225，如果内存允许可以改成int
int result=0,stack[16],temp1;	//有符号，只能向下取整
//fu数组里面只有符号，stack数组里面只有数字
void main()
{
	unsigned char i,j;
	LCD_Init();
	while(1)
	{
		keynum = MatrixKey();
		keynum1 = Key();
		switch(keynum)
		{
			case 1:
				LCD_ShowNum(1,position,1,1);
				zhong[position-1] = 1;	//把输入的数据先存入中缀数组
				position++;		//先显示后移位
				break;
			case 2:
				LCD_ShowNum(1,position,2,1);
				zhong[position-1] = 2;
				position++;
				break;
			case 3:
				LCD_ShowNum(1,position,3,1);
				zhong[position-1] = 3;
				position++;
				break;
			case 4:
				LCD_ShowChar(1,position,'(');
				zhong[position-1] = '(';
				position++;
				break;
			case 5:
				LCD_ShowNum(1,position,4,1);
				zhong[position-1] = 4;
				position++;
				break;
			case 6:
				LCD_ShowNum(1,position,5,1);
				zhong[position-1] = 5;
				position++;
				break;
			case 7:
				LCD_ShowNum(1,position,6,1);
				zhong[position-1] = 6;
				position++;
				break;
			case 8:
				LCD_ShowChar(1,position,')');
				zhong[position-1] = ')';
				position++;
				break;
			case 9:
				LCD_ShowNum(1,position,7,1);
				zhong[position-1] = 7;
				position++;
				break;
			case 10:
				LCD_ShowNum(1,position,8,1);
				zhong[position-1] = 8;
				position++;
				break;
			case 11:
				LCD_ShowNum(1,position,9,1);
				zhong[position-1] = 9;
				position++;
				break;
			case 12:
				LCD_ShowString(1,13,"sqrt");
				flag3 = 1;		//用于判定模式
				break;
			case 13:
				LCD_ShowNum(1,position,0,1);
				zhong[position-1] = 0;
				position++;
				break;
			case 14:
				position--;		//消除前一个字符，需要先移位
				LCD_ShowChar(1,position,' ');
				zhong[position-1] = '\0';
				break;
			case 15:
				LCD_ShowChar(2,1,'=');
				flag = 1;		//开始计算
				temp = position;	//记录位置
				break;
			case 16:
				LCD_ShowString(1,13,"pow");
				flag5 = 1;
				break;
			default:
				break;
		}
		
		switch(keynum1)
		{
			case 1:
				if(flag5) LCD_ShowChar(1,position,',');	//如果是pow模式，K1键表示的就是逗号
				else LCD_ShowChar(1,position,'+');
				zhong[position-1] = '+';
				position++;
				break;
			case 2:
				LCD_ShowChar(1,position,'-');
				zhong[position-1] = '-';
				position++;
				break;
			case 3:
				LCD_ShowChar(1,position,'*');
				zhong[position-1] = '*';
				position++;
				break;
			case 4:
				LCD_ShowChar(1,position,'/');
				zhong[position-1] = '/';
				position++;
				break;
			default:
				break;
		}
		
		if(flag)
		{
			flag = 0;
			position = 0;	//清零来反复利用，position用于记录在fu符号栈中的位置
			for(i=0;i<temp-1;i++)
			{
				if(zhong[i]>=0 && zhong[i]<=9)	//如果是0~9的数字
				{
					num+=zhong[i];	//首先把数字
					if(zhong[i+1]>=0 && zhong[i+1]<=9 && i!=temp-2)	//因为是i+1，加一个判断防止越界
						num*=10;
					else
					{
						strncat(hou,&num,1);	//如果后面没有跟数字，就推入后缀数组
						num = 0;						//推入后清零
					}
					//position++;
				}
				else
				{
					//P2 = 0x00;
					switch(zhong[i])
					{
						case '(':
							strncat(fu,&zhong[i],1);
							left_pos = position;			//用left_pos存储左括号位置
							position++;
							flag1 = 1;		//有括号暂时不推，1只是有左括号，2是右括号闭合推出，0是无括号
							break;
						
						case ')':
							right_pos = position;
							position = left_pos;	//重置位置
							flag1 = 2;
							break;
						
						case '+':
							if(position)
							for(j=position-1;j>=0;j--)
							{
								if(fu[j]=='+' || fu[j]=='-' || fu[j]=='*' || fu[j]=='/')	//把优先级大于等于自身的符号都推出
								{
									strncat(hou,&fu[j],1);
									fu[j] = '\0';		//推出的同时要清零
									position--;		//推出了一位要移位
								}
								else if(flag1==1 && fu[j]=='(')	//双保险，遇到左括号停止推出
											{
												position = j+1;
												break;
											}
								if(!j)	//如果是第0个就跳出循环，避免死循环（内存够其实设置char就行，这里懒得改了
									break;
							}
							fu[position] = '+';
							position++;		//与前面程序保持一致，取下一位作为position
							break;
							
							case '-':
								if(position)
								for(j=position-1;j>=0;j--)
								{
									if(fu[j]=='+' || fu[j]=='-' || fu[j]=='*' || fu[j]=='/')
									{
										strncat(hou,&fu[j],1);
										fu[j] = '\0';
										position--;		//移位
									}
									else if(flag1==1 && fu[j]=='(')
												{
													position = j+1;
													break;
												}
									if(!j)	//如果是第0个就跳出循环，避免死循环
										break;
								}
								fu[position] = '-';
								position++;		//与前面程序保持一致，取下一位作为position
								break;
							
							case '*':
								if(position)
								for(j=position-1;j>=0;j--)
								{
									if(fu[j]=='*' || fu[j]=='/')
									{
										strncat(hou,&fu[j],1);
										fu[j] = '\0';
										position--;		//移位
									}
									else if(flag1==1 && fu[j]=='(')
												{
													position = j+1;
													break;
												}
									if(!j)	//如果是第0个就跳出循环，避免死循环
										break;
								}
								fu[position] = '*';
								position++;		//与前面程序保持一致，取下一位作为position
								break;
								
							case '/':
								if(position)
								for(j=position-1;j>=0;j--)
								{
									if(fu[j]=='*' || fu[j]=='/')
									{
										strncat(hou,&fu[j],1);
										fu[j] = '\0';
										position--;		//移位
									}
									else if(flag1==1 && fu[j]=='(')
												{
													position = j+1;
													break;
												}
									if(!j)	//如果是第0个就跳出循环，避免死循环
										break;
								}
								fu[position] = '/';
								position++;		//与前面程序保持一致，取下一位作为position
								break;
								
						default:
							break;
					}
				}
				
				if(flag1==2)	//如果两边括号都存在
				{
					flag1 = 0;	
					fu[left_pos] = fu[right_pos] = '\0';
					for(j=right_pos-1;j>left_pos;j--)
					{
						strncat(hou,&fu[j],1);	//边推出边把fu数组清零
						fu[j] = '\0';
					}
					right_pos = 225;
					if(left_pos)
					for(j=left_pos-1;j>=0;j--)
					{
						if(fu[j]=='(')
						{
							left_pos = j;
							
							break;
						}
						if(!j)
							break;
					}
				}
				
				if(i==temp-2)
				{
					//P2 = 0x00;
					if(position)	//不要忘了等于0的情况！！在这里没发现，兜了一个小时...
					for(j=position-1;j>=0;j--)
					{
						strncat(hou,&fu[j],1);
						//fu[j] = '\0';
						if(!j)
							break;
					}
					//P2 = 0x00;
					memset(zhong,'\0',sizeof(zhong));
					//memset(fu,'\0',sizeof(fu));
					//LCD_ShowString(2,15,"OK");
				}
			}
			
			if(flag3)
				result = sqrt(hou[0]);	//后缀数组第一个元素肯定是第一个数字
			
			else if(flag5)
				result = pow(hou[0],hou[1]);	//因为没有符号，所以正好是前两个数字

			
//			LCD_ShowNum(2,6,strlen(fu),2);
//			LCD_ShowString(2,8,hou);
		else
		{
						position = 0;	//再用一次position
				
				for(i=0;i<strlen(hou);i++)
				{
					flag4 = 1;
					switch(hou[i])
					{
						case '+':
							result = stack[position-2] + stack[position-1];
							stack[position-2] = result;
							stack[position-1] = '\0';
							position--;
							flag4 = 0;
							break;
						case '-':
							result = stack[position-2] - stack[position-1];
							stack[position-2] = result;
							stack[position-1] = '\0';
							position--;
							flag4 = 0;
							break;
						case '*':
							result = stack[position-2] * stack[position-1];
							stack[position-2] = result;
							stack[position-1] = '\0';
							position--;
							flag4 = 0;
							break;
						case '/':
							result = stack[position-2] / stack[position-1];
							stack[position-2] = result;
							stack[position-1] = '\0';
							position--;
							flag4 = 0;
							break;
						default:
							break;
					}
					if(hou[i]>=0 && hou[i]<=255 && flag4)
					{
						stack[position] = hou[i];
						position++;
					}
				}
		}	

			if(result>0)		//有几位显示几位
			{
				temp1 = result;
				while(temp1)
				{
					temp1/=10;
					cnt++;
				}
				LCD_ShowNum(2,2,result,cnt);
			}
			
			else if(result==0)
				LCD_ShowNum(2,2,0,1);
			
			else
			{
				result*=-1;
				temp1 = result;
				while(temp1)
				{
					temp1/=10;
					cnt++;
				}
				LCD_ShowChar(2,2,'-');
				LCD_ShowNum(2,3,result,cnt);
			}
		}
		
	}
}



























