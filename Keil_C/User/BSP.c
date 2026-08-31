#include "BSP.h"

// 板级支持包
void BSP_GPIO_Init(void)
{
    // 配置 P2.0~P2.7 为推挽输出模式 (LED1~LED4 阳极 / LED5 阴极)
    GPIO_Init(GPIO2, GPIO_PIN_ALL, GPIO_MODE_OUT_PP);
    // 配置 P1.4(COM1), P1.7(COM2), P1.5(LED5阳极), P1.6(LED5阳极) 为推挽输出模式
    GPIO_Init(GPIO1, GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7, GPIO_MODE_OUT_PP);
    // 配置 P5.1 为单线通讯推挽输出模式并初始置低
    GPIO_Init(GPIO5, GPIO_PIN_1, GPIO_MODE_OUT_PP);
    P51 = 0;

        // 配置 P1.1 为输入上拉模式 (红外接收脚)
    GPIO_Init(GPIO1, GPIO_PIN_1, GPIO_MODE_IN_PU); // P1.1 输入上拉模式
    P11 = 1;            // 必须释放输出锁存器写 1，否则读管脚电平始终为 0

    // 配置 P1.1 为 INT0 下降沿触发中断 (低优先级，保证不阻塞 Timer0 高速显示刷新)
    INT0F |= (1 << 1);  // P1.1 下降沿触发使能
    INT0R &= ~(1 << 1); // 关闭上升沿触发
    TCON |= 0x01;       // IT0 = 1: 设置 INT0 为边沿触发模式 (防止电平触发死循环)
    TCON &= 0xFD;       // 清除 INT0 中断标志位 (IE0 = 0)
    IP &= ~0x01;        // 设置 INT0 为低优先级中断
    EINT0 = 1;          // 开启外部中断 0 (INT0)
    EA = 1;             // 开启总中断
}

/**
  * @brief  基本定时器0初始化 (用于 500us 精准硬件中断，驱动 LED 矩阵与数码管扫描，彻底消除频闪)
  * @note   系统主频 Fsys = 10MHz (SC92R436默认Fosc/2), Timer0 选 1T 模式 (10MHz, 1 tick = 0.1us)
  *         500us = 5000 ticks, 65536 - 5000 = 60536 (0xEC78)
  * @param  None
  * @retval None
  */
void BSP_Timer0_Init(void)
{
    TMCON |= 0x01;  // Timer0 时钟源选 Fsys 1T 模式 (10MHz)
    TMOD &= 0xF0;   // 清除 Timer0 原有模式
    TMOD |= 0x01;   // 设置 Timer0 为 16 位定时器模式 (Mode 1)
    TH0 = 0xEC;     // 500us 初始装载值
    TL0 = 0x78;
    TF0 = 0;        // 清除溢出标志
    IP |= 0x02;     // 设置 Timer0 (LED 扫描) 为高优先级中断，保证 LED 扫描绝对流畅无频闪
    ET0 = 1;        // 开启 Timer0 中断
    TR0 = 1;        // 启动 Timer0
}

/**
  * @brief  基本定时器1初始化 (用于红外脉宽精确测量硬件秒表)
  * @note   Fsys = 10MHz, 12T 模式 (1 tick = 1.2us, 16位最大计时 78.6ms，无溢出)
  */
void BSP_Timer1_Init(void)
{
    TMCON &= ~0x02; // Timer1 选 12T 模式 (1 tick = 1.2us)
    TMOD &= 0x0F;   // 清除 Timer1 原有模式
    TMOD |= 0x10;   // 设置 Timer1 为 16 位定时器模式 (Mode 1)
    TH1 = 0;
    TL1 = 0;
    TF1 = 0;
    ET1 = 0;        // 无需开启 Timer1 中断 (仅作为自由计数秒表)
    TR1 = 1;        // 启动 Timer1
}

/**
  * @brief  硬件微秒级延时函数 (基于 Timer0)
  * @param  us: 延时微秒数
  * @retval None
  */
void Delay_us(uint16_t us)
{
    uint16_t ticks;
    uint16_t val;

    // 确保 Timer0 配置正确
    TMCON |= 0x01;
    TMOD &= 0xF0;
    TMOD |= 0x01;
    ET0 = 0;

    while (us > 6000)
    {
        // 6000us: 6000 * 10 = 60000 ticks, 65536 - 60000 = 5536 (0x15A0)
        TH0 = 0x15;
        TL0 = 0xA0;
        TF0 = 0;
        TR0 = 1;
        while (!TF0);
        TR0 = 0;
        TF0 = 0;
        us -= 6000;
    }

    if (us > 0)
    {
        ticks = us * 10;
        val = 65536 - ticks;
        TH0 = (uint8_t)(val >> 8);
        TL0 = (uint8_t)(val & 0xFF);
        TF0 = 0;
        TR0 = 1;
        while (!TF0);
        TR0 = 0;
        TF0 = 0;
    }
}

/**
  * @brief  硬件毫秒级延时函数 (基于 Timer0)
  * @param  ms: 延时毫秒数
  * @retval None
  */
void Delay_ms(uint16_t ms)
{
    // 确保 Timer0 配置正确
    TMCON |= 0x01;
    TMOD &= 0xF0;
    TMOD |= 0x01;
    ET0 = 0;

    while (ms--)
    {
        // 1ms: 1000us * 10 = 10000 ticks, 65536 - 10000 = 55536 (0xD8F0)
        TH0 = 0xD8;
        TL0 = 0xF0;
        TF0 = 0;
        TR0 = 1;
        while (!TF0);
        TR0 = 0;
        TF0 = 0;
    }
}

/**
  * @brief  硬件 10 微秒软件延时函数 (基于 10MHz 1T 8051，耗时约 10us)
  * @param  None
  * @retval None
  */
void Delay_10us(void)
{
    unsigned char data i;
    for (i = 0; i < 20; i++)
    {
        _nop_();
    }
}

