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
  * @brief  外部中断 0 (INT0) 服务函数 - 负责 P1.1 红外 NEC 帧数据高精度接收与解码
  * @note   interrupt 0
  */
void INT0Interrupt(void) interrupt 0
{
    uint8_t data i, j;
    uint16_t data timeout;
    uint8_t data high_time;

    // 1. 清除 INT0 中断标志位 (TCON.1)
    TCON &= 0xFD;

    // 2. 引导码低电平检测 (兼容 NEC 9ms 与 TC9012 4.5ms 等各类前导码)
    // 正常 9ms 约 800~900 次计数，4.5ms 约 400~450 次计数
    timeout = 0;
    while (P11 == 0)
    {
        Delay_10us();
        timeout++;
        if (timeout > 1200) // 超过 12ms 超时退出
        {
            TCON &= 0xFD;
            return;
        }
    }
    // 引导低电平有效范围检查: 2.5ms ~ 11ms (250 ~ 1100 次计数)
    // 过滤掉 LED 矩阵扫描等引起的短脉冲干扰 (<100us)
    if (timeout < 250)
    {
        TCON &= 0xFD;
        return;
    }

    // 3. 引导码高电平检测 (兼容 4.5ms 与 2.25ms 连发引导高电平)
    timeout = 0;
    while (P11 == 1)
    {
        Delay_10us();
        timeout++;
        if (timeout > 650) // 超过 6.5ms 超时退出
        {
            TCON &= 0xFD;
            return;
        }
    }
    // 引导高电平有效范围检查: 1.8ms ~ 5.8ms (180 ~ 580 次计数)
    if (timeout < 180)
    {
        TCON &= 0xFD;
        return;
    }

    // 4. 接收 32 位数据 (4 字节: 用户码, 用户反码, 数据码, 数据反码)
    for (i = 0; i < 4; i++)
    {
        IrData[i] = 0; // 每字节接收前清零
        for (j = 0; j < 8; j++)
        {
            // A. 等待每位起始 560us 低电平 (约 40~70 次计数)
            timeout = 0;
            while (P11 == 0)
            {
                Delay_10us();
                timeout++;
                if (timeout > 120) // 超过 1.2ms 超时退出
                {
                    TCON &= 0xFD;
                    return;
                }
            }

            // B. 测量当前位的高电平宽度 (Bit0: 560us, Bit1: 1680us)
            high_time = 0;
            while (P11 == 1)
            {
                Delay_10us();
                high_time++;
                if (high_time > 230) // 超过 2.4ms 超时退出
                {
                    TCON &= 0xFD;
                    return;
                }
            }

            // C. 依据高电平宽度判决 0 与 1 (LSB 低位先发)
            // '0' (560us) 约 40~55 次计数
            // '1' (1680us) 约 120~160 次计数
            // 判决阈值优化取 70 (处于 45 与 140 正中心，容错率最高)
            IrData[i] >>= 1;
            if (high_time > 70)
            {
                IrData[i] |= 0x80;
            }
        }
    }

    // 5. 32 位红外帧接收完成，置位完成标志 (支持标准 NEC、扩展 NEC 及各类遥控码)
    bIrReceivedFlag = 1;

    // 退出前再次清除由于 32 位脉冲产生的 INT0 挂起标志，防止产生空中断
    TCON &= 0xFD;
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
