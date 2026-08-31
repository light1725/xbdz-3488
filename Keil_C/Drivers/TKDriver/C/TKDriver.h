//*************************************************************************************************
//  Copyright (c) 
//	文件名称	:  SensorMethod.h
//	作者		: 
//	模块功能	:  触控算法头文件
// 	版本	    :
// 	更改记录	:
//	注意事项	:    
//************************************************************************************************
#ifndef	_TKDriver_H
#define	_TKDriver_H

typedef	enum
{
	Circle = 0,		//滑轮
	Bar = 1			//滑条
}TKSlideModuleType;

typedef struct
{
	TKSlideModuleType	TypeFlag;				//(需修改)		滑动块类型,bar:为滑条，Circle:为滑轮
	unsigned 	char  	TKChannel[16];	 		//(需修改)		按照滑动顺序，依次将使用到的滑条按键通道存入数组6->5->4->3滑动值逐渐变大
	unsigned 	char 	UsingTKChannelNumber;	//(需修改)		当前滑动模块使用的TK通道数量
	unsigned 	char 	SideLevel;	            //(需修改)		滑动输出的档位最大级数（从1算起）

	
	int 				SUBData;		        //(可修改)		DDiffer值<SUB_DATA该Differ值无效，会设置为0，屏蔽干扰（修改灵敏度）  该值建议默认 
	int 				LIBData;		        //Differ值>LIB_DATA表示有键（修改灵敏度）该值建议设置为阈值的四分之一到三分之一
	

	unsigned 	char 	TKOrderChannel[16];		//(无需修改)		存放内部TK通道排序都的index
	unsigned 	char 	MAXUpdateCount;			//(无需修改)		扫描多少轮无滑条按键即更新基线，默认10   可修改
	unsigned 	char    LastOutValue;			//(无需修改)		记录上一次输出的值
	unsigned 	int 	OutValue;				//(无需修改)		滑动输出值，通过该值获取输出结果
	unsigned 	int  	UpdateBaseLineNumber;	//(无需修改)		基线更新计数
	unsigned	int		CouplingValue;			//(无需修改)		耦合参数范围(100~200)，参数过小会出现出值缺失,例如滑动出值OutValue为1->2->3->5->6->7,参数过大会出现出值重叠,例如滑动出值OutValue为1->2->3->4->3->4->5->6->7
	unsigned	int		DebugCouplingValue;		//(无需修改)		耦合参数，DeBug值,用于调试，调试时输出该值，滑动滑动模块取输出的最小值，根据最小值调节CouplingValue耦合参数
	unsigned	int	    TriggerFlagCount;		//(无需修改)		滑动模块触发计数标志
	
}TKSlideModulePCB;

//<<<Use SPTML>>>
#define TypeFlag0 wheel //TypeFlag0 
#define UsingTKChannelNumber0 0 //UsingTKChannelNumber0 
#define SideLevel0 0 //SideLevel0 
#define TKChannel0 0 //TKChannel0 
#define LIBData0 0 //LIBData0 
#define TypeFlag1 wheel //TypeFlag1 
#define UsingTKChannelNumber1 0 //UsingTKChannelNumber1 
#define SideLevel1 0 //SideLevel1 
#define TKChannel1 0 //TKChannel1 
#define LIBData1 0 //LIBData1 
#define TypeFlag2 wheel //TypeFlag2 
#define UsingTKChannelNumber2 0 //UsingTKChannelNumber2 
#define SideLevel2 0 //SideLevel2 
#define TKChannel2 0 //TKChannel2 
#define LIBData2 0 //LIBData2 
#define TypeFlag3 wheel //TypeFlag3 
#define UsingTKChannelNumber3 0 //UsingTKChannelNumber3 
#define SideLevel3 0 //SideLevel3 
#define TKChannel3 0 //TKChannel3 
#define LIBData3 0 //LIBData3 
#define SCD_TK_Type 1 //SCD_TK_Type 
#define SCD_Wheel 0 //SCD_Wheel 
#define SCD_Slider 0 //SCD_Slider 
#define SCD_Key 1 //SCD_Key 
extern unsigned char xdata SOCAPI_TouchKeyStatus;
extern TKSlideModulePCB   TKSlideModulePCBArray[];
extern unsigned long int TouchKeyScan();
extern void TouchKeyInit();
extern void TouchKeyRestart();
//<<<end of SPTML>>>


	


//外部变量
extern 	unsigned 	char	xdata	ConfirmTouchCnt;														
extern 	unsigned 	int		xdata 	RawData[];			 				
extern 	unsigned 	int		xdata	BaseLine[];	
extern	unsigned  	int	 	xdata  	FilterData[];	
extern	unsigned 	int 	xdata 	CurrentSensorKey;		 				
extern 	unsigned	char  	xdata 	RestAreaCnt[]; 					 
extern 	unsigned	char  	xdata 	TouchCnt[];
extern 	unsigned	char  	xdata 	NoTouchCnt[];  				 			  
extern  unsigned	char 	xdata 	CurrentChannel[];
extern  unsigned    char    xdata   LowFingerDataCnt[]; 			 
extern 				int     xdata 	DifferAccum[];
extern  unsigned	char  	xdata	FloatAreaCnt[]; 
extern 				char	xdata	SetNoiseThreshold;
extern  unsigned 	char	xdata	MultipleDealTpye;	
extern  unsigned 	char    xdata   ICHG_RawData_Ratio;
extern  unsigned 	char 	xdata  	IsInNosicValue;
extern  unsigned 	char 	xdata  	BigNosicCount; 					    //大数据干扰计数		

#endif 
