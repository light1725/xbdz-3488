//*************************************************************************************************
//Copyright (c) 深圳市赛元微电子有限公司
//文件名称:  S_TouchKeyCFG.h
//作者: 
//模块功能:  触控键配置文件
//版本:  V0.2
//更改记录:
//************************************************************************************************
#ifndef __S_TOUCHKEYCFG_H__
#define __S_TOUCHKEYCFG_H__
#define		    SOCAPI_SET_TOUCHKEY_TOTAL					  5
#define			SOCAPI_SET_TOUCHKEY_CHANNEL					  0x000000F8
#define			SOCAPI_SET_TOUCHKEY_CHANNEL2			      0x00000000
unsigned int  code TKCFG[17] = {0,0,0,5,10,3000,200,100,2,0,0,4,0,1,65535,65535,95}; 
unsigned char code TKChannelCfg[5][8]={
0x05,0x1e,0x04,0x08,0x07,0x05,0x03,0x40,
0x05,0x1e,0x04,0x08,0x0e,0x05,0x03,0x40,
0x05,0x1e,0x04,0x08,0x0f,0x05,0x03,0x40,
0x05,0x1e,0x04,0x08,0x0d,0x05,0x03,0x5c,
0x05,0x1e,0x04,0x08,0x09,0x05,0x03,0x24,
};
#endif
