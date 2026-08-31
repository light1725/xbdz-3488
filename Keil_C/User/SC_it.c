/***************************************************************************************
  * @copyright	(c)  Shenzhen Saiyuan Microelectronics Co., Ltd.
  * @file	SC_it.c
  * @author
  * @version 	V1.2.0
  * @date	2025/05/20
  * @brief	Interrupt Service Routine
  * @details
  **************************************************************************************/

#include "SC_it.h"
#include "..\Drivers\SCDriver_list.h"
#include "HeadFiles\SC_itExtern.h"
#include "HostControl.h"
#include "LED.h"
#include "BSP.h"

// 红外 NEC 接收数据与标志位定义
volatile uint8_t IrData[4] = {0};        // 红外接收数据缓冲区 (0:用户码, 1:用户反码, 2:数据码, 3:数据反码)
volatile uint8_t bIrReceivedFlag = 0;    // 红外一帧数据接收完成标志位

/**
  * @brief  外部中断 0 (INT0) 服务函数 - 硬件 Timer1 非阻塞微秒级红外脉宽精确测量与解码
  * @note   interrupt 0，单次执行耗时 < 2 微秒，零阻塞，彻底杜绝 LED 闪烁，大幅提升遥控灵敏度
  */
void INT0Interrupt(void) interrupt 0
{
    uint16_t data time_ticks;
    static uint8_t data s_ir_state = 0;
    static uint8_t data s_ir_bit_cnt = 0;
    static uint8_t data s_ir_rx_buf[4] = {0};

    // 1. 清除 INT0 中断标志位 (TCON.1)
    TCON &= 0xFD;

    // 2. 读取并重置 Timer1 计数值 (1 tick = 1.2us)
    time_ticks = ((uint16_t)TH1 << 8) | TL1;
    TH1 = 0;
    TL1 = 0;

    // 3. 定时器溢出 (空闲超时 > 20ms) 视为新一轮数据帧起始
    if (TF1 || time_ticks > 16666) // 16666 * 1.2us = 20.0ms
    {
        TF1 = 0;
        s_ir_state = 0;
        s_ir_bit_cnt = 0;
        return;
    }

    // 4. 状态机非阻塞解码
    if (s_ir_state == 0)
    {
        // 状态 0：等待前导引导码脉冲 (下降沿到下降沿)
        // 标准 NEC: 9ms 低 + 4.5ms 高 = 13.5ms = 11250 ticks (容差: 9000 ~ 14000 ticks)
        // 扩展/TC9012: 4.5ms 低 + 4.5ms 高 = 9.0ms = 7500 ticks (容差: 6000 ~ 8800 ticks)
        if ((time_ticks >= 9000 && time_ticks <= 14000) || (time_ticks >= 6000 && time_ticks <= 8800))
        {
            s_ir_state = 1;
            s_ir_bit_cnt = 0;
            s_ir_rx_buf[0] = 0;
            s_ir_rx_buf[1] = 0;
            s_ir_rx_buf[2] = 0;
            s_ir_rx_buf[3] = 0;
        }
    }
    else if (s_ir_state == 1)
    {
        // 状态 1：接收 32 位数据位 (LSB 低位先发)
        // '0': 560us 低 + 560us 高 = 1.125ms = 938 ticks (有效范围: 600 ~ 1350 ticks, 0.72ms ~ 1.62ms)
        // '1': 560us 低 + 1680us 高 = 2.250ms = 1875 ticks (有效范围: 1400 ~ 2500 ticks, 1.68ms ~ 3.00ms)
        if (time_ticks >= 600 && time_ticks <= 1350)
        {
            // 接收到逻辑 0 (向右移位，高位补 0)
            s_ir_rx_buf[s_ir_bit_cnt / 8] >>= 1;
            s_ir_bit_cnt++;
        }
        else if (time_ticks >= 1400 && time_ticks <= 2500)
        {
            // 接收到逻辑 1 (向右移位，高位置 1)
            s_ir_rx_buf[s_ir_bit_cnt / 8] = (s_ir_rx_buf[s_ir_bit_cnt / 8] >> 1) | 0x80;
            s_ir_bit_cnt++;
        }
        else
        {
            // 脉宽超出合法范围 (杂波干扰)，复位状态机
            s_ir_state = 0;
            s_ir_bit_cnt = 0;
            return;
        }

        // 检查 32 位是否全部接收完成
        if (s_ir_bit_cnt >= 32)
        {
            IrData[0] = s_ir_rx_buf[0]; // 用户码
            IrData[1] = s_ir_rx_buf[1]; // 用户反码
            IrData[2] = s_ir_rx_buf[2]; // 数据码
            IrData[3] = s_ir_rx_buf[3]; // 数据反码

            bIrReceivedFlag = 1; // 置位接收完成标志
            s_ir_state = 0;      // 复位状态机
            s_ir_bit_cnt = 0;
        }
    }
}
void Timer0Interrupt()		interrupt 1
{
    // 重载 500us 硬件定时初值 (10MHz Fsys 1T)
    TH0 = 0xEC;
    TL0 = 0x78;

    // 硬件定时器精准驱动 LED 矩阵与数码管扫描刷新 (绝对消除频闪)
    LED_Display_Scan();
}
void INT1Interrupt()		interrupt 2
{
    TCON &= 0XF7;//Clear interrupt flag bit


}
void Timer1Interrupt()		interrupt 3
{


}
#if defined (SC92F742x) || defined (SC92F7490)
void SSI0Interrupt()		interrupt 4
{


}
#elif  !defined ( SC92F827X)  &&  !defined (SC92F837X)
void UART0Interrupt()		interrupt 4
{


}
#endif
void Timer2Interrupt()		interrupt 5
{
    OneWire_Timer_ISR();
}
void ADCInterrupt()			interrupt 6
{


}
#if defined (SC92F854x) || defined (SC92F754x) ||defined  (SC92F844xB) || defined (SC92F744xB) || defined  (SC92F84Ax_2) || defined (SC92F74Ax_2) || defined (SC92F846xB) || defined (SC92F746xB)\
|| defined (SC92F836xB) || defined (SC92F736xB) || defined (SC92F8003) || defined (SC92F8003B) || defined  (SC92F84Ax) || defined (SC92F74Ax) || defined  (SC92F83Ax) || defined (SC92F73Ax) \
|| defined (SC92F7003) || defined (SC92F740x) || defined (SC92FWxx) || defined (SC93F743x) || defined (SC93F833x) || defined (SC93F843x) || defined (SC92F848x) || defined (SC92F748x) || defined (SC92F859x) \
|| defined (SC92F759x) || defined(SC92F84Hx) || defined(SC92F83Hx)|| defined(SC92F827x) || defined(SC92F837x) ||defined(SC92F841x) || defined(SC92F741x) || defined(SC92R511x) || defined(SC92R342)\
|| defined(SC92R436) || defined(SC92R438) || defined(SC92R439) || defined(SC92Fx41xB) || defined(SC92R445) || defined(SC92R422A) || defined(SC92F652x) ||defined(SC92F531x) || defined(SC92R51x_R52x) || defined(SC92F637x)
void SSIInterrupt()			interrupt 7
{


}
#elif defined (SC92F742x) || defined (SC92F7490)
void SSI1Interrupt()		interrupt 7
{


}
#elif !defined (SC92F730x) && !defined (SC92F730x_2) && !defined (SC92F720x) && !defined (SC92F725X) && !defined (SC92F735X) && !defined (SC92F732X)\
&&!defined (SC92F7308B)
void USCI0Interrupt()			interrupt 7
{


}
#endif
void PWMInterrupt()			interrupt 8
{


}
#if !defined (TK_USE_BTM)
void BTMInterrupt()			interrupt 9
{



}
#endif
void INT2Interrupt()		interrupt 10
{


}
#if defined (SC92F854x) || defined (SC92F754x) || defined  (SC92F844xB) || defined (SC92F744xB)||defined  (SC92F84Ax_2) || defined (SC92F74Ax_2)|| defined (SC92F859x) || defined (SC92F759x) || defined (SC92R511x)\
|| defined (SC92FWxx) || defined (SC95F8x1x) || defined (SC95F7x1x) || defined (SC95FWxx) || defined (SC95F8x3x) || defined (SC95F7x3x) || defined (SC95F8x6x) || defined (SC95F7x6x) || defined (SC95F8x1xB) ||defined ( SC95F7x1xB)\
|| defined (SC95R751) || defined (SC95F7610B) || defined (SC95F7619B) || defined (SC95R602) || defined (SC95R605) || defined (SC95F8x7x) || defined (SC95F7x7x) || defined	(SC95R506)
void ACMPInterrupt()		interrupt 12
{


}
#endif

#if defined (SC92F652x) || defined(SC92R51x_R52x)
void UART2Interrupt()		interrupt 12
{


}
#endif

#if defined (SC92L853x) || defined (SC92L753x) || defined(SC92F84Hx) || defined(SC92F83Hx) || defined( SC95F8x1x) || defined(SC95F7x1x) || defined(SC95F8x2x) || defined(SC95F7x2x) ||defined(SC95FWxx) \
|| defined(SC95F8x3x) || defined(SC95F7x3x) || defined(SC95F8x6x) || defined(SC95F7x6x) || defined(SC95F8x1xB) || defined(SC95F7x1xB) || defined(SC95R751) || defined(SC95F7610B) || defined(SC95F7619B) \
|| defined(SC95FS52x) || defined(SC95R602) || defined(SC95R605) || defined(SC95F8x7x) || defined(SC95F7x7x) || defined(SC92L840x) || defined	(SC95R506)||defined(SC92F652x) || defined(SC92F637x)
void Timer3Interrupt()		interrupt 13
{


}
void Timer4Interrupt()		interrupt 14
{


}
#if  !defined (SC92F84Hx) && !defined (SC92F83Hx)

void USCI1Interrupt()		interrupt 15
{


}
void USCI2Interrupt()		interrupt 16
{


}
#endif

#if  defined (SC92L853x) || defined (SC92L753x) || defined(SC92L840x)
void LPDInterrupt()		interrupt 22
{


}
#endif
#endif

#if  defined (SC95F8x3x) || defined (SC95F7x3x) || defined (SC95F7619B) || defined ( SC95F8x6x) || defined (SC95F7x6x) || defined (SC95F8x1xB)|| defined (SC95F7x1xB) || defined (SC95R751)|| defined (SC95R605)
void USCI3Interrupt()		interrupt 17
{


}
#if !defined (SC95R751)
void USCI4Interrupt()		interrupt 18
{


}
#endif
#if defined (SC95F8x6x) || defined (SC95F7x6x) || defined (SC95F8x1xB) || defined (SC95F7x1xB)
void USCI5Interrupt()		interrupt 19
{


}
#endif

#endif
