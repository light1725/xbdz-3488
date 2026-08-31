//*************************************************************************************************
//  Copyright (c) 	深圳市赛元微电子股份有限公司
//	文件:  TKDriver.c
//	模块功能:  触控底层驱动文件
//************************************************************************************************
#include "S_TouchKeyCFG.h"
#include "TKDriver.h"
#include "stdio.h"

/*PSW*/
sfr 	TK_PSW	    = 	0xD0;
sbit 	TK_CY		= 	TK_PSW^7;

//===========================================================================
//全局变量
unsigned char xdata SOCAPI_TouchKeyStatus; // bit7-一轮扫描完成标志 1:完成 0:未完成
//全局变量不可修改
unsigned int  xdata RawData[SOCAPI_SET_TOUCHKEY_TOTAL];			
unsigned int  xdata BaseLine[SOCAPI_SET_TOUCHKEY_TOTAL];
unsigned int  xdata FilterData[SOCAPI_SET_TOUCHKEY_TOTAL];												
unsigned char xdata RestAreaCnt[SOCAPI_SET_TOUCHKEY_TOTAL]; 			
unsigned char xdata TouchCnt[SOCAPI_SET_TOUCHKEY_TOTAL];				
unsigned char xdata NoTouchCnt[SOCAPI_SET_TOUCHKEY_TOTAL];  			
unsigned char xdata CurrentChannel[SOCAPI_SET_TOUCHKEY_TOTAL];						     
unsigned char xdata LowFingerDataCnt[SOCAPI_SET_TOUCHKEY_TOTAL];
unsigned char xdata FloatAreaCnt[SOCAPI_SET_TOUCHKEY_TOTAL]; 
unsigned char xdata BaseLineAdjusttmp[SOCAPI_SET_TOUCHKEY_TOTAL]; 	
int           xdata DifferAccum[SOCAPI_SET_TOUCHKEY_TOTAL]; 
char	      xdata SetNoiseThreshold;
unsigned char xdata ConfirmTouchCnt;
unsigned char xdata MultipleDealTpye = 0; 

//自定义变量
unsigned int  xdata UpdateBaseLNum;
unsigned int  xdata MultipleLNum;

//外部接口
extern unsigned char data CurrentChannelMax;
extern bit  bMultiple;
extern bit  GetIsNeedUpdateBaseline(void);
extern void SetNeedUpdateBaseline(void);
extern unsigned long int SensorKeyFlag(void);
extern void MultipleDeal(unsigned char CycleCnt);
extern void TouchKey_Service(void);

#define SOCAPI_CFG_CYCLE_CNT         32
#define SOCAPI_CFG_OVERLOW_MAX_COUNT 10
#define SOCAPI_CFG_RESET_BASELINE_CNT 10

#define SOCAPI_SET_CS_FUNCTION       1
#define SOCAPI_INHIBITION_ZONE       8
#define SOCAPI_MAX_KEY_MUTIPLE       300
#define SOCAPI_MAX_KEY_NUM_INVALID   3

#define AppType               0
#define IsDoubleKey           1
#define AirSeparationDistance 2
#define CONFIRMTOUCHCNT       3
#define INIT_AUTO_UPDATE_TIME 4
#define SET_KEY_CONTI_TIME    5  
#define SET_SYNC_UPDATE       6
#define SET_UPDATE_SPEED      7	
#define AUTO_UPDATE_TIME      8
#define FilteredKValue        9
#define SET_ANTIJAM           10
#define BAUD                  11
#define DwellTime             12
#define SaveTime              13
#define NOISE                 16

#define SET_TOUCH_FREQ        0
#define SET_RESOLUTION        1
#define SET_GAIN_CFG          2
#define SCANTIME              3
#define SET_ICHA              4
#define FINGER_THRESHOLD_H    6
#define FINGER_THRESHOLD_L    7

unsigned char code CFG_OVERLOW_MAX_COUNT = SOCAPI_CFG_OVERLOW_MAX_COUNT;
unsigned char code CFG_RESET_BASELINE_CNT = SOCAPI_CFG_RESET_BASELINE_CNT;	
unsigned char code CFG_CYCLE_CNT = SOCAPI_CFG_CYCLE_CNT;

unsigned int SetOneKeyPushResetTime(void)   
{	  
	return TKCFG[SET_KEY_CONTI_TIME];
}

unsigned int GetBaselineUpdateThreshold(void)
{
	return TKCFG[SET_UPDATE_SPEED]; 
}

unsigned char GetInitAutoUpdateTime(void)
{
	return TKCFG[INIT_AUTO_UPDATE_TIME];
}

unsigned char GetCsFunction(void)
{
	return SOCAPI_SET_CS_FUNCTION; 
}

unsigned char SetCModMode(void)
{
	return 0; // 0: 内部电容模式 / 默认CMOD配置
}

unsigned int GetCurrFingerValue(unsigned char i)
{ 
	return TKChannelCfg[i][FINGER_THRESHOLD_H]*256 + TKChannelCfg[i][FINGER_THRESHOLD_L];
}

unsigned char GetScanTimeValue(unsigned char i)
{ 
	return TKChannelCfg[i][SCANTIME];
}

unsigned char IsDoubleKeyOrSlideKey(void)
{
    return TKCFG[IsDoubleKey];
}

unsigned char GetBaseLineAdjustValue(unsigned char i)
{	
     return BaseLineAdjusttmp[i]; 
}

unsigned char GetUpConfirmCnt(void)
{
	return ConfirmTouchCnt >> 1;
}

unsigned char GetTKYzCnt(void)
{
	return (ConfirmTouchCnt / 3);
}

unsigned int GetTKYzThreshold(unsigned char i)
{	
	unsigned int SetFingerThresholdtmp; 
	SetFingerThresholdtmp = GetCurrFingerValue(i); 
    SetFingerThresholdtmp = SetFingerThresholdtmp * SOCAPI_INHIBITION_ZONE / 10;
	return SetFingerThresholdtmp;
}

void CurrentSensorChoose(void)
{
	unsigned char data i = 0;
	unsigned char data Ctk_Channel_mark = 0;
	unsigned long int data CurrentSensorKey; 		 
	
	CurrentSensorKey = SOCAPI_SET_TOUCHKEY_CHANNEL; 
		
	for(i=0; i<32; i++)
	{
		if(CurrentSensorKey & ((unsigned long int)0x01 << i))
		{
			CurrentChannel[Ctk_Channel_mark] = i; // 记录通道号
			Ctk_Channel_mark++;
			if(Ctk_Channel_mark >= SOCAPI_SET_TOUCHKEY_TOTAL)
				break;
		}		
	}
	CurrentChannelMax = Ctk_Channel_mark; // 当前有效通道数
}

unsigned char GetCfgMsg(unsigned char i)
{
	switch(i)
	{ 
		case 0:  return TKChannelCfg[0][SET_TOUCH_FREQ];
		case 1:  return TKChannelCfg[0][SET_RESOLUTION];
		case 2:  return TKChannelCfg[0][SET_GAIN_CFG];
		case 3:  return GetBaseLineAdjustValue(0);
		case 4:  return TKCFG[SET_ANTIJAM];
		default: return 0; 	 	
	}
}

void TouchKeyCFGInit(void)
{
	unsigned char data i;
	ConfirmTouchCnt = TKCFG[CONFIRMTOUCHCNT];
	SetNoiseThreshold = TKCFG[NOISE];
	CurrentSensorChoose(); 
	for(i=0; i<CurrentChannelMax; i++)
	{
	    BaseLineAdjusttmp[i] = TKChannelCfg[i][SET_ICHA];	
	} 
	UpdateBaseLNum = 0; 
}

unsigned long int TouchKeyScan(void)
{
	unsigned char data t;
    unsigned char data MultipleCnt = 0;
	unsigned long int data Keyvalue; 
	unsigned long int data KeyData = 0; 	
	
	if(GetIsNeedUpdateBaseline() == 0)
	{
		Keyvalue = SensorKeyFlag(); // 获取底层各通道按键标志 (bit 0 对应通道 0, bit 1 对应通道 1 ...)
		for(t=0; t<CurrentChannelMax; t++)
		{
			if(Keyvalue & ((unsigned long int)0x01 << t))
			{
				KeyData |= ((unsigned long int)0x01 << (CurrentChannel[t]));              
				MultipleCnt++;							
			}
		}                
		if(MultipleCnt >= 2)
		{			
			bMultiple = 1;			
			if(MultipleCnt >= SOCAPI_MAX_KEY_NUM_INVALID)
			{
				SetNeedUpdateBaseline();
			}
			else
			{					
				if(IsDoubleKeyOrSlideKey())
				{
					bMultiple = 0;
				} 				 
			}			
		}			

		if(bMultiple == 0)
		{		
			if(KeyData != 0x0)
			{			
				UpdateBaseLNum++; 
			}
			else	
			{
				UpdateBaseLNum = 0; 	
			} 
		}	
		else
		{   
			MultipleLNum++; 
			KeyData = 0x00;
		}

		if(UpdateBaseLNum >= SetOneKeyPushResetTime())
		{
 			SetNeedUpdateBaseline(); 
			UpdateBaseLNum = 0;
		}
				
		if(MultipleLNum > SOCAPI_MAX_KEY_MUTIPLE)
 		{
			SetNeedUpdateBaseline(); 
			MultipleDealTpye = 1; 
			MultipleLNum = 0;
		}  
	}			
	else
	{
		MultipleDeal(TKCFG[AUTO_UPDATE_TIME]);
	}  
	
	return KeyData;
}

void CTK_ISR(void) interrupt 11
{
   TouchKey_Service();
}
