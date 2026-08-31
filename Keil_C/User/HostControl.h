#ifndef _HOST_CONTROL_H_
#define _HOST_CONTROL_H_

#include "sc92f.h"
#include "BSP.h"

/*******************************************************************************
 * 1. 常量与默认用户码定义
 *******************************************************************************/
#define ONEWIRE_BYTE0           0xFF    // Byte 0: 0xFF
#define ONEWIRE_BYTE1           0xFF    // Byte 1: 0xFF
#define ONEWIRE_BYTE2           0xFE    // Byte 2: 0xFE
#define ONEWIRE_BYTE3           0xC7    // Byte 3: 0xC7

#define ONEWIRE_USER_CODE       0xFF    // 默认用户码
#define CMD_POWER_ON            0x0E    // 开机命令码
#define CMD_POWER_OFF           0x0C    // 关机命令码

extern volatile bit g_p51_out;

/*******************************************************************************
 * 2. 基础位脉冲与底层发送引擎
 *******************************************************************************/
void PWM_SendWide(void);
void PWM_SendNarrow(void);
void PWM_SendSync(void);
void Send_My_PWM_Waveform(void);
void Send_My_PWM_Waveform_on(void);
void PWM_SendFrame(uint8_t b1, uint8_t b2, uint8_t b3, uint8_t b4);
void OneWire_Send4Bytes(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3);
void OneWire_SendRawFrame(uint8_t user_code, uint8_t cmd_code);

/*******************************************************************************
 * 3. 系统基础控制波形（开关机、心跳、独立照明）
 *******************************************************************************/
void OneWire_Sendinitial(void);
void OneWire_SendPowerOn(void);
void OneWire_SendPowerOff(void);
void OneWire_SendLightOn(void);
void OneWire_SendLightOff(void);
void OneWire_SendPowerOnAndLightOn(void);
void OneWire_SendPowerOnAndWind1(void);
void OneWire_SendPowerOnAndWind1_LightOn(void);
void OneWire_SendPowerOnAndWind2(void);
void OneWire_SendPowerOnAndWind2_LightOn(void);
void OneWire_SendPowerOnAndWind3(void);
void OneWire_SendPowerOnAndWind3_LightOn(void);

/*******************************************************************************
 * 4. 基础风机档位波形（无照明）
 *******************************************************************************/
// 加风模式
void OneWire_SendWindUp1(void);
void OneWire_SendWindUp2(void);
void OneWire_SendWindUp3(void);
void OneWire_CancelWindUp(void);

// 减风模式
void OneWire_SendWindDown3(void);
void OneWire_SendWindDown2(void);
void OneWire_SendWindDown1(void);
void OneWire_CancelWindDown(void);

/*******************************************************************************
 * 5. 风机档位 + 照明开启波形（无定时）
 *******************************************************************************/
void OneWire_SendWindUp1_LightOn(void);
void OneWire_SendWindUp2_LightOn(void);
void OneWire_SendWindUp3_LightOn(void);
void OneWire_SendWindDown3_LightOn(void);
void OneWire_SendWindDown2_LightOn(void);
void OneWire_SendWindDown1_LightOn(void);

/*******************************************************************************
 * 6. 加风 1/2/3 档 + 照明开 + 定时 1~9 分钟波形
 *******************************************************************************/
// 加风 1 档 + 照明开 + 定时
void OneWire_SendWindUp1_LightOn_9min(void);
void OneWire_SendWindUp1_LightOn_8min(void);
void OneWire_SendWindUp1_LightOn_7min(void);
void OneWire_SendWindUp1_LightOn_6min(void);
void OneWire_SendWindUp1_LightOn_5min(void);
void OneWire_SendWindUp1_LightOn_4min(void);
void OneWire_SendWindUp1_LightOn_3min(void);
void OneWire_SendWindUp1_LightOn_2min(void);
void OneWire_SendWindUp1_LightOn_1min(void);

// 加风 2 档 + 照明开 + 定时
void OneWire_SendWindUp2_LightOn_9min(void);
void OneWire_SendWindUp2_LightOn_8min(void);
void OneWire_SendWindUp2_LightOn_7min(void);
void OneWire_SendWindUp2_LightOn_6min(void);
void OneWire_SendWindUp2_LightOn_5min(void);
void OneWire_SendWindUp2_LightOn_4min(void);
void OneWire_SendWindUp2_LightOn_3min(void);
void OneWire_SendWindUp2_LightOn_2min(void);
void OneWire_SendWindUp2_LightOn_1min(void);

// 加风 3 档 + 照明开 + 定时
void OneWire_SendWindUp3_LightOn_9min(void);
void OneWire_SendWindUp3_LightOn_8min(void);
void OneWire_SendWindUp3_LightOn_7min(void);
void OneWire_SendWindUp3_LightOn_6min(void);
void OneWire_SendWindUp3_LightOn_5min(void);
void OneWire_SendWindUp3_LightOn_4min(void);
void OneWire_SendWindUp3_LightOn_3min(void);
void OneWire_SendWindUp3_LightOn_2min(void);
void OneWire_SendWindUp3_LightOn_1min(void);

/*******************************************************************************
 * 7. 减风 1/2/3 档 + 照明开 + 定时 1~9 分钟波形
 *******************************************************************************/
// 减风 3 档 + 照明开 + 定时
void OneWire_SendWindDown3_LightOn_9min(void);
void OneWire_SendWindDown3_LightOn_8min(void);
void OneWire_SendWindDown3_LightOn_7min(void);
void OneWire_SendWindDown3_LightOn_6min(void);
void OneWire_SendWindDown3_LightOn_5min(void);
void OneWire_SendWindDown3_LightOn_4min(void);
void OneWire_SendWindDown3_LightOn_3min(void);
void OneWire_SendWindDown3_LightOn_2min(void);
void OneWire_SendWindDown3_LightOn_1min(void);

// 减风 2 档 + 照明开 + 定时
void OneWire_SendWindDown2_LightOn_9min(void);
void OneWire_SendWindDown2_LightOn_8min(void);
void OneWire_SendWindDown2_LightOn_7min(void);
void OneWire_SendWindDown2_LightOn_6min(void);
void OneWire_SendWindDown2_LightOn_5min(void);
void OneWire_SendWindDown2_LightOn_4min(void);
void OneWire_SendWindDown2_LightOn_3min(void);
void OneWire_SendWindDown2_LightOn_2min(void);
void OneWire_SendWindDown2_LightOn_1min(void);

// 减风 1 档 + 照明开 + 定时
void OneWire_SendWindDown1_LightOn_9min(void);
void OneWire_SendWindDown1_LightOn_8min(void);
void OneWire_SendWindDown1_LightOn_7min(void);
void OneWire_SendWindDown1_LightOn_6min(void);
void OneWire_SendWindDown1_LightOn_5min(void);
void OneWire_SendWindDown1_LightOn_4min(void);
void OneWire_SendWindDown1_LightOn_3min(void);
void OneWire_SendWindDown1_LightOn_2min(void);
void OneWire_SendWindDown1_LightOn_1min(void);

/*******************************************************************************
 * 8. 延时模式：3秒设置/调整期间波形（无照明）
 *******************************************************************************/
// 减风 3 档设置期
void OneWire_SendDelayMode_ENTER(void);
void OneWire_SendDelayMode_ENTER_sub3_9min(void);
void OneWire_SendDelayMode_ENTER_sub3_8min(void);
void OneWire_SendDelayMode_ENTER_sub3_7min(void);
void OneWire_SendDelayMode_ENTER_sub3_6min(void);
void OneWire_SendDelayMode_ENTER_sub3_5min(void);
void OneWire_SendDelayMode_ENTER_sub3_4min(void);
void OneWire_SendDelayMode_ENTER_sub3_3min(void);
void OneWire_SendDelayMode_ENTER_sub3_2min(void);
void OneWire_SendDelayMode_ENTER_sub3_1min(void);

// 减风 2 档设置期
void OneWire_SendDelayMode_ENTER_sub2_9min(void);
void OneWire_SendDelayMode_ENTER_sub2_8min(void);
void OneWire_SendDelayMode_ENTER_sub2_7min(void);
void OneWire_SendDelayMode_ENTER_sub2_6min(void);
void OneWire_SendDelayMode_ENTER_sub2_5min(void);
void OneWire_SendDelayMode_ENTER_sub2_4min(void);
void OneWire_SendDelayMode_ENTER_sub2_3min(void);
void OneWire_SendDelayMode_ENTER_sub2_2min(void);
void OneWire_SendDelayMode_ENTER_sub2_1min(void);

// 减风 1 档设置期
void OneWire_SendDelayMode_ENTER_sub1_9min(void);
void OneWire_SendDelayMode_ENTER_sub1_8min(void);
void OneWire_SendDelayMode_ENTER_sub1_7min(void);
void OneWire_SendDelayMode_ENTER_sub1_6min(void);
void OneWire_SendDelayMode_ENTER_sub1_5min(void);
void OneWire_SendDelayMode_ENTER_sub1_4min(void);
void OneWire_SendDelayMode_ENTER_sub1_3min(void);
void OneWire_SendDelayMode_ENTER_sub1_2min(void);
void OneWire_SendDelayMode_ENTER_sub1_1min(void);

// 加风 1 档设置期
void OneWire_SendDelayMode_add1_9min(void);
void OneWire_SendDelayMode_add1_8min(void);
void OneWire_SendDelayMode_add1_7min(void);
void OneWire_SendDelayMode_add1_6min(void);
void OneWire_SendDelayMode_add1_5min(void);
void OneWire_SendDelayMode_add1_4min(void);
void OneWire_SendDelayMode_add1_3min(void);
void OneWire_SendDelayMode_add1_2min(void);
void OneWire_SendDelayMode_add1_1min(void);

// 加风 2 档设置期
void OneWire_SendDelayMode_add2_9min(void);
void OneWire_SendDelayMode_add2_8min(void);
void OneWire_SendDelayMode_add2_7min(void);
void OneWire_SendDelayMode_add2_6min(void);
void OneWire_SendDelayMode_add2_5min(void);
void OneWire_SendDelayMode_add2_4min(void);
void OneWire_SendDelayMode_add2_3min(void);
void OneWire_SendDelayMode_add2_2min(void);
void OneWire_SendDelayMode_add2_1min(void);

// 加风 3 档设置期
void OneWire_SendDelayMode_add3_9min(void);
void OneWire_SendDelayMode_add3_8min(void);
void OneWire_SendDelayMode_add3_7min(void);
void OneWire_SendDelayMode_add3_6min(void);
void OneWire_SendDelayMode_add3_5min(void);
void OneWire_SendDelayMode_add3_4min(void);
void OneWire_SendDelayMode_add3_3min(void);
void OneWire_SendDelayMode_add3_2min(void);
void OneWire_SendDelayMode_add3_1min(void);

/*******************************************************************************
 * 9. 延时模式：倒计时确认生效波形（无照明）
 *******************************************************************************/
// 减风 3 档倒计时
void OneWire_SendDelayMode_9min(void);
void OneWire_SendDelayMode_8min(void);
void OneWire_SendDelayMode_7min(void);
void OneWire_SendDelayMode_6min(void);
void OneWire_SendDelayMode_5min(void);
void OneWire_SendDelayMode_4min(void);
void OneWire_SendDelayMode_3min(void);
void OneWire_SendDelayMode_2min(void);
void OneWire_SendDelayMode_1min(void);
void OneWire_SendDelayMode_Exit(void);

// 减风 2 档倒计时
void OneWire_SendDelayMode2_9min(void);
void OneWire_SendDelayMode2_8min(void);
void OneWire_SendDelayMode2_7min(void);
void OneWire_SendDelayMode2_6min(void);
void OneWire_SendDelayMode2_5min(void);
void OneWire_SendDelayMode2_4min(void);
void OneWire_SendDelayMode2_3min(void);
void OneWire_SendDelayMode2_2min(void);
void OneWire_SendDelayMode2_1min(void);

// 减风 1 档倒计时
void OneWire_SendDelayMode1_9min(void);
void OneWire_SendDelayMode1_8min(void);
void OneWire_SendDelayMode1_7min(void);
void OneWire_SendDelayMode1_6min(void);
void OneWire_SendDelayMode1_5min(void);
void OneWire_SendDelayMode1_4min(void);
void OneWire_SendDelayMode1_3min(void);
void OneWire_SendDelayMode1_2min(void);
void OneWire_SendDelayMode1_1min(void);

/*******************************************************************************
 * 10. 延时退出 / 倒计时结束波形（无照明）
 *******************************************************************************/
// 加风 1 档退出
void OneWire_SendDelayMode1_1min_end(void);
void OneWire_SendDelayMode1_2min_end(void);
void OneWire_SendDelayMode1_3min_end(void);
void OneWire_SendDelayMode1_4min_end(void);
void OneWire_SendDelayMode1_5min_end(void);
void OneWire_SendDelayMode1_6min_end(void);
void OneWire_SendDelayMode1_7min_end(void);
void OneWire_SendDelayMode1_8min_end(void);
void OneWire_SendDelayMode1_9min_end(void);

// 加风 2 档退出
void OneWire_SendDelayMode2_1min_end(void);
void OneWire_SendDelayMode2_2min_end(void);
void OneWire_SendDelayMode2_3min_end(void);
void OneWire_SendDelayMode2_4min_end(void);
void OneWire_SendDelayMode2_5min_end(void);
void OneWire_SendDelayMode2_6min_end(void);
void OneWire_SendDelayMode2_7min_end(void);
void OneWire_SendDelayMode2_8min_end(void);
void OneWire_SendDelayMode2_9min_end(void);

// 加风 3 档退出
void OneWire_SendDelayMode3_1min_end(void);
void OneWire_SendDelayMode3_2min_end(void);
void OneWire_SendDelayMode3_3min_end(void);
void OneWire_SendDelayMode3_4min_end(void);
void OneWire_SendDelayMode3_5min_end(void);
void OneWire_SendDelayMode3_6min_end(void);
void OneWire_SendDelayMode3_7min_end(void);
void OneWire_SendDelayMode3_8min_end(void);
void OneWire_SendDelayMode3_9min_end(void);

// 减风 1 档退出（离散备用接口）
void OneWire_SendDelayMode1_1min_end_sub(void);
void OneWire_SendDelayMode1_2min_end_sub(void);
void OneWire_SendDelayMode1_3min_end_sub(void);
void OneWire_SendDelayMode1_4min_end_sub(void);
void OneWire_SendDelayMode1_5min_end_sub(void);
void OneWire_SendDelayMode1_6min_end_sub(void);
void OneWire_SendDelayMode1_7min_end_sub(void);
void OneWire_SendDelayMode1_8min_end_sub(void);
void OneWire_SendDelayMode1_9min_end_sub(void);

// 减风 2 档退出（离散备用接口）
void OneWire_SendDelayMode2_1min_end_sub(void);
void OneWire_SendDelayMode2_2min_end_sub(void);
void OneWire_SendDelayMode2_3min_end_sub(void);
void OneWire_SendDelayMode2_4min_end_sub(void);
void OneWire_SendDelayMode2_5min_end_sub(void);
void OneWire_SendDelayMode2_6min_end_sub(void);
void OneWire_SendDelayMode2_7min_end_sub(void);
void OneWire_SendDelayMode2_8min_end_sub(void);
void OneWire_SendDelayMode2_9min_end_sub(void);

// 减风 3 档退出（离散备用接口）
void OneWire_SendDelayMode3_1min_end_sub(void);
void OneWire_SendDelayMode3_2min_end_sub(void);
void OneWire_SendDelayMode3_3min_end_sub(void);
void OneWire_SendDelayMode3_4min_end_sub(void);
void OneWire_SendDelayMode3_5min_end_sub(void);
void OneWire_SendDelayMode3_6min_end_sub(void);
void OneWire_SendDelayMode3_7min_end_sub(void);
void OneWire_SendDelayMode3_8min_end_sub(void);
void OneWire_SendDelayMode3_9min_end_sub(void);

/*******************************************************************************
 * 11. 加档/减档 1/2/3 档 定时 + 照明开 退出波形函数接口
 *******************************************************************************/
// 加风 1 档 + 照明开 退出
void OneWire_SendWindUp1_LightOn_1min_end(void);
void OneWire_SendWindUp1_LightOn_2min_end(void);
void OneWire_SendWindUp1_LightOn_3min_end(void);
void OneWire_SendWindUp1_LightOn_4min_end(void);
void OneWire_SendWindUp1_LightOn_5min_end(void);
void OneWire_SendWindUp1_LightOn_6min_end(void);
void OneWire_SendWindUp1_LightOn_7min_end(void);
void OneWire_SendWindUp1_LightOn_8min_end(void);
void OneWire_SendWindUp1_LightOn_9min_end(void);

// 加风 2 档 + 照明开 退出
void OneWire_SendWindUp2_LightOn_1min_end(void);
void OneWire_SendWindUp2_LightOn_2min_end(void);
void OneWire_SendWindUp2_LightOn_3min_end(void);
void OneWire_SendWindUp2_LightOn_4min_end(void);
void OneWire_SendWindUp2_LightOn_5min_end(void);
void OneWire_SendWindUp2_LightOn_6min_end(void);
void OneWire_SendWindUp2_LightOn_7min_end(void);
void OneWire_SendWindUp2_LightOn_8min_end(void);
void OneWire_SendWindUp2_LightOn_9min_end(void);

// 加风 3 档 + 照明开 退出
void OneWire_SendWindUp3_LightOn_1min_end(void);
void OneWire_SendWindUp3_LightOn_2min_end(void);
void OneWire_SendWindUp3_LightOn_3min_end(void);
void OneWire_SendWindUp3_LightOn_4min_end(void);
void OneWire_SendWindUp3_LightOn_5min_end(void);
void OneWire_SendWindUp3_LightOn_6min_end(void);
void OneWire_SendWindUp3_LightOn_7min_end(void);
void OneWire_SendWindUp3_LightOn_8min_end(void);
void OneWire_SendWindUp3_LightOn_9min_end(void);

// 减风 1 档 + 照明开 退出
void OneWire_SendWindDown1_LightOn_1min_end(void);
void OneWire_SendWindDown1_LightOn_2min_end(void);
void OneWire_SendWindDown1_LightOn_3min_end(void);
void OneWire_SendWindDown1_LightOn_4min_end(void);
void OneWire_SendWindDown1_LightOn_5min_end(void);
void OneWire_SendWindDown1_LightOn_6min_end(void);
void OneWire_SendWindDown1_LightOn_7min_end(void);
void OneWire_SendWindDown1_LightOn_8min_end(void);
void OneWire_SendWindDown1_LightOn_9min_end(void);

// 减风 2 档 + 照明开 退出
void OneWire_SendWindDown2_LightOn_1min_end(void);
void OneWire_SendWindDown2_LightOn_2min_end(void);
void OneWire_SendWindDown2_LightOn_3min_end(void);
void OneWire_SendWindDown2_LightOn_4min_end(void);
void OneWire_SendWindDown2_LightOn_5min_end(void);
void OneWire_SendWindDown2_LightOn_6min_end(void);
void OneWire_SendWindDown2_LightOn_7min_end(void);
void OneWire_SendWindDown2_LightOn_8min_end(void);
void OneWire_SendWindDown2_LightOn_9min_end(void);

// 减风 3 档 + 照明开 退出
void OneWire_SendWindDown3_LightOn_1min_end(void);
void OneWire_SendWindDown3_LightOn_2min_end(void);
void OneWire_SendWindDown3_LightOn_3min_end(void);
void OneWire_SendWindDown3_LightOn_4min_end(void);
void OneWire_SendWindDown3_LightOn_5min_end(void);
void OneWire_SendWindDown3_LightOn_6min_end(void);
void OneWire_SendWindDown3_LightOn_7min_end(void);
void OneWire_SendWindDown3_LightOn_8min_end(void);
void OneWire_SendWindDown3_LightOn_9min_end(void);

/*******************************************************************************
 * 12. 延时调整 / 3秒倒计时波形（带照明）
 *******************************************************************************/
// 减风 3 档 + 照明开 + 3秒延时调节
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_9min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_8min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_7min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_6min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_5min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_4min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_3min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_2min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_1min(void);

// 减风 2 档 + 照明开 + 3秒延时调节
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_9min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_8min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_7min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_6min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_5min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_4min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_3min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_2min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_1min(void);

// 减风 1 档 + 照明开 + 3秒延时调节
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_9min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_8min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_7min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_6min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_5min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_4min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_3min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_2min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_1min(void);

// 加风 1 档 + 照明开 + 3秒延时调节
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_9min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_8min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_7min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_6min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_5min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_4min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_3min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_2min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_1min(void);

// 加风 2 档 + 照明开 + 3秒延时调节
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_9min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_8min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_7min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_6min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_5min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_4min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_3min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_2min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_1min(void);

// 加风 3 档 + 照明开 + 3秒延时调节
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_9min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_8min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_7min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_6min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_5min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_4min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_3min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_2min(void);
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_1min(void);

/*******************************************************************************
 * 13. 综合动态查表与调度接口
 *******************************************************************************/
void OneWire_SendNormalWaveform(uint8_t gear, uint8_t is_add_mode, uint8_t is_light_on);
void OneWire_SendDelayModeByState(uint8_t gear, uint8_t minutes, uint8_t is_add_mode, uint8_t is_setting, uint8_t is_light_on);
void OneWire_SendDelayEndByState(uint8_t gear, uint8_t minutes, uint8_t is_add_mode, uint8_t is_light_on);
void OneWire_SendDelayModeByGear(uint8_t gear, uint8_t minutes, uint8_t is_add_mode, uint8_t is_setting);
void OneWire_SendDelayMode_End(uint8_t gear, uint8_t minutes);
void OneWire_SendDelayMode_LightOn_End(uint8_t gear, uint8_t minutes, uint8_t is_add_mode);
void OneWire_SendTimerMode(void);
void OneWire_SendCommand(uint8_t cmd);

/*******************************************************************************
 * 14. Timer2 后台硬件中断非阻塞发送引擎
 *******************************************************************************/
extern volatile uint8_t g_tx_frame[4];
extern volatile uint8_t g_frame_120ms_tick;
void OneWire_Timer_Init(void);
void OneWire_SetCurrentFrame(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3);
void OneWire_Timer_ISR(void);

// 兼容别名
#define OneWire_Timer1_Init()   OneWire_Timer_Init()
#define OneWire_Timer1_ISR()    OneWire_Timer_ISR()
#define IR_SendLightOn()        OneWire_SendLightOn()
#define IR_SendLightOff()       OneWire_SendLightOff()
#define IR_SendCommand(cmd)     OneWire_SendCommand(cmd)
#define IR_Tx_Init()            do { P51 = 0; g_p14_out = 0; } while(0)

#endif /* _HOST_CONTROL_H_ */
