#ifndef __BSP_H__
#define __BSP_H__

#include "SC_Init.h"
#include "HeadFiles\SysFunVarDefine.h"
#include <intrins.h>

// 红外 NEC 接收数据与标志位
extern volatile uint8_t IrData[4];
extern volatile uint8_t bIrReceivedFlag;

/**
  * @brief  板级 GPIO 初始化
  * @note   配置 P2.0, P2.1, P2.6, P2.7 为推挽输出并置高
  *         配置 P1.4 为推挽输出并置低
  * @param  None
  * @retval None
  */
void BSP_GPIO_Init(void);

/**
  * @brief  基本定时器0初始化
  */
void BSP_Timer0_Init(void);

/**
  * @brief  基本定时器1初始化 (用于红外 NEC 硬件微秒级非阻塞脉宽测量)
  */
void BSP_Timer1_Init(void);

/**
  * @brief  硬件 10 微秒延时函数 (用于红外 NEC 软件定时解码)
  */
void Delay_10us(void);

/**
  * @brief  硬件微秒级延时函数 (基于 Timer0)
  * @param  us: 延时微秒数
  */
void Delay_us(uint16_t us);

/**
  * @brief  硬件毫秒级延时函数 (基于 Timer0)
  * @param  ms: 延时毫秒数
  */
void Delay_ms(uint16_t ms);

/**
  * @brief  读取内部 1/4 VDD 通道 12 位 ADC 转换值 (基于内部 2.4V 基准源)
  * @retval 12 位 ADC 值 (VDD=5.0V 时约 2133, VDD=4.03V 时约 1720)
  */
uint16_t BSP_Get_VDD_ADC(void);

#endif /* __BSP_H__ */

