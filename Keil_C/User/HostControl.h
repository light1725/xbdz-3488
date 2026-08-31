#ifndef _HOST_CONTROL_H_
#define _HOST_CONTROL_H_

#include "sc92f.h"
#include "BSP.h"

/*******************************************************************************
 * 1. 全局变量声明
 *******************************************************************************/
extern volatile bit g_p51_out;
extern volatile uint8_t g_tx_frame[4];
extern volatile uint8_t g_frame_120ms_tick;

/*******************************************************************************
 * 2. 核心动态生成与控制引擎
 *******************************************************************************/
/**
  * @brief  统一单线波形动态生成引擎 (基于原厂 16 模滚动序列号与线性校验和数学模型)
  * @param  gear: 当前风机档位 (0: 停机/待机, 1: 1档, 2: 2档, 3: 3档)
  * @param  is_light_on: 照明状态 (0: 关, 1: 开)
  * @param  is_new_action: 是否为新的按键动作 (1: 触发 H2 自减 1, 0: 维持当前 H2 仅刷新物理状态)
  */
void OneWire_UpdateState(uint8_t gear, uint8_t is_light_on, uint8_t is_new_action);

/*******************************************************************************
 * 3. 业务包装接口 (兼容现有主逻辑调用)
 *******************************************************************************/
void OneWire_SendPowerOn(void);
void OneWire_SendPowerOff(void);
void OneWire_SendLightOn(void);
void OneWire_SendLightOff(void);
void OneWire_SendNormalWaveform(uint8_t gear, uint8_t is_add_mode, uint8_t is_light_on);
void OneWire_SendDelayModeByState(uint8_t gear, uint8_t minutes, uint8_t is_add_mode, uint8_t is_setting, uint8_t is_light_on);
void OneWire_SendDelayEndByState(uint8_t gear, uint8_t minutes, uint8_t is_add_mode, uint8_t is_light_on);

// 遥控直达开机组合接口
void OneWire_SendPowerOnAndLightOn(void);
void OneWire_SendPowerOnAndWind1(void);
void OneWire_SendPowerOnAndWind1_LightOn(void);
void OneWire_SendPowerOnAndWind2(void);
void OneWire_SendPowerOnAndWind2_LightOn(void);
void OneWire_SendPowerOnAndWind3(void);
void OneWire_SendPowerOnAndWind3_LightOn(void);

/*******************************************************************************
 * 4. Timer2 后台硬件中断非阻塞发送引擎
 *******************************************************************************/
void OneWire_Timer_Init(void);
void OneWire_SetCurrentFrame(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3);
void OneWire_Timer_ISR(void);

// 兼容别名
#define OneWire_Timer1_Init()   OneWire_Timer_Init()
#define OneWire_Timer1_ISR()    OneWire_Timer_ISR()
#define IR_SendLightOn()        OneWire_SendLightOn()
#define IR_SendLightOff()       OneWire_SendLightOff()
#define IR_SendCommand(cmd)     OneWire_UpdateState(0, 0, 1)
#define IR_Tx_Init()            do { P51 = 0; g_p51_out = 0; } while(0)

#endif /* _HOST_CONTROL_H_ */

