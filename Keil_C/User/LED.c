#include "BSP.h"
#include "LED.h"

// 引脚分组宏定义
#define LED_GRP_A    (GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_6 | GPIO_PIN_7) // P2.0, P2.1, P2.6, P2.7 (LED1, LED4 阳极)
#define LED_GRP_B    (GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5) // P2.2, P2.3, P2.4, P2.5 (LED2, LED3 阳极)
#define LED_COM1     GPIO_PIN_4                                          // P1.4 (LED1, LED2 阴极)
#define LED_COM2     GPIO_PIN_7                                          // P1.7 (LED3, LED4 阴极)
#define LED_COM3     (GPIO_PIN_5 | GPIO_PIN_6)                           // P1.5, P1.6 (LED5 阴极)

// 引用 main.c 中的 5 颗 LED 独立亮度级别 (0: 灭, 1: 50% 亮度, 2: 100% 亮度)
extern unsigned char led1_level;
extern unsigned char led2_level;
extern unsigned char led3_level;
extern unsigned char led4_level;
extern unsigned char led5_level;

// 数码管全局控制变量
unsigned char seg_on = 0;       // 0: 关, 1: 开
unsigned char seg_num = 0;      // 当前显示的数字 (默认0)
unsigned char seg_flash_en = 0; // 数码管 500ms 闪烁使能 (0: 关, 1: 开)

static unsigned char scan_phase = 0;     // 扫描相位标志 (0~7)
static unsigned char led1_subphase = 0;  // LED1 硬件占空比微调子相位标志 (0: 正常相位起始, 1: 剩余关断尾部)
static unsigned char pwm_cycle = 0;      // 软件 PWM 占空比分频计数器
static unsigned int  flash_tick_cnt = 0; // 500us 硬件定时器节拍计数器 (1000 节拍 = 500ms)
static unsigned char flash_state = 1;    // 闪烁亮灭状态 (1: 亮, 0: 灭)

/**
  * @brief  重置数码管 500ms 闪烁节拍相位 (立即从点亮半周期开始)
  */
void LED_Reset_Flash(void)
{
    ET0 = 0;
    flash_tick_cnt = 0;
    flash_state = 1;
    ET0 = 1;
}

/**
  * @brief  LED 矩阵与数码管分时动态扫描引擎 (支持 4 颗按键灯、LED5 与数码管独立显示)
  * @note   通过时间片轮转实现各通道独立去耦合点亮，彻底消除低频闪烁与重影
  */
void LED_Display_Scan(void)
{
    unsigned char grp;

    // =========================================================================
    // LED1 (延时键) 硬件级微秒占空比裁剪子相位：
    // 在 500us 相位内，LED1 导通 330us 后进入此分支提前关断 LED1 阳极 170us，
    // 保持 LED2 继续导通满 500us，消除 LED1 因硬件并联电流偏大而比其他按键亮的问题
    // =========================================================================
    if (led1_subphase != 0)
    {
        led1_subphase = 0;
        TH0 = (uint8_t)(T0_RELOAD_LED1_OFF >> 8);
        TL0 = (uint8_t)(T0_RELOAD_LED1_OFF & 0xFF);
        P2 &= ~LED_GRP_A; // 仅关闭 LED1 阳极，不影响同相位的 LED2
        return;
    }
    
    // =========================================================================
    // 500ms 闪烁时基引擎 (由 500us 硬件定时器精准驱动，1000 节拍 = 500.0ms)
    // =========================================================================
    if (seg_flash_en)
    {
        if (++flash_tick_cnt >= 1000)
        {
            flash_tick_cnt = 0;
            flash_state = !flash_state; // 每 500ms 翻转一次 (500ms 亮, 500ms 灭)
        }
    }
    else
    {
        flash_state = 1; // 非闪烁模式下保持常亮
        flash_tick_cnt = 0;
    }
    
    // 若所有 LED 均为关闭状态且数码管关闭，则输出全关断
    if (led1_level == 0 && led2_level == 0 && led3_level == 0 && led4_level == 0 && led5_level == 0 && seg_on == 0)
    {
        KEY_LED_ALL_OFF();
        return;
    }
    
    // =========================================================================
    // 关机待机模式：LED5 为柔和微光待机，其他按键灯与数码管全关
    // 规格要求：微光占空比软件分频，导通期 P2=0xFF, P1.6=0；关断期 P2=0x00, P1.6=1
    // 关断期同步拉低 P2=0x00，彻底消除断电掉电瞬间 P2 残余高电平泄放导致电源键(LED5)闪一下的问题
    // =========================================================================
    if (led1_level == 0 && led2_level == 0 && led3_level == 0 && led4_level == 0 && seg_on == 0)
    {
        if (led5_level > 0)
        {
            IO14 = 1;  // COM1 (P1.4) 截止
            IO17 = 1;  // COM2 (P1.7) 截止
            IO15 = 1;  // COM_DIGIT (P1.5) 为高电平 (数码管截止)
            
            if (++pwm_cycle >= STANDBY_PWM_PERIOD)
            {
                pwm_cycle = 0;
            }
            
            if (pwm_cycle < STANDBY_BRIGHTNESS_LEVEL)
            {
                P2 = 0xFF; // P2.0, P2.1, P2.2, P2.3, P2.4, P2.5, P2.6, P2.7 为高电平
                IO16 = 0;  // COM_LED5 (P1.6) 为低电平 (点亮 LED5 微光)
            }
            else
            {
                IO16 = 1;  // COM_LED5 (P1.6) 截止 (关断)
                P2 = 0x00; // 同步拉低阳极，防止掉电瞬间残余电荷导致 LED5 闪烁
            }
        }
        else
        {
            KEY_LED_ALL_OFF();
        }
        return;
    }
    
    // =========================================================================
    // 关键消影：开机扫描状态下进入每一相位前，先将所有 COM 阴极引脚全部截止置高 (1)
    // 杜绝前一相位的 P2 残余高电平在 COM 切换瞬间对任何 LED 产生瞬态微弱导通
    // =========================================================================
    IO14 = 1; // COM1 (P1.4) 截止
    IO17 = 1; // COM2 (P1.7) 截止
    IO16 = 1; // COM_LED5 (P1.6) 截止
    IO15 = 1; // COM_DIGIT (P1.5) 截止
    P2 = 0x00; // 彻底拉低阳极，释放寄生电荷消影
    
    // --- 500us 硬件定时器精准驱动各扫描相位 (250Hz 全局超高频刷新，彻底杜绝肉眼频闪) ---
    if (scan_phase == 0)
    {
        scan_phase = 1;
        // 相位 0：COM1 选通 (控制 LED1、LED2 50% 基础亮度)
        if (led1_level > 0 || led2_level > 0)
        {
            grp = 0;
            if (led1_level > 0)
            {
                grp |= LED_GRP_A;
                led1_subphase = 1;
                TH0 = (uint8_t)(T0_RELOAD_LED1_ON >> 8);
                TL0 = (uint8_t)(T0_RELOAD_LED1_ON & 0xFF);
            }
            if (led2_level > 0) grp |= LED_GRP_B;
            
            P2 = grp; // 原子更新 P2 阳极
            IO14 = 0; // 选通 COM1 (开启 LED1/LED2 阴极)
        }
        return;
    }
    else if (scan_phase == 1)
    {
        scan_phase = 2;
        // 相位 1：COM1 高亮增强帧 (仅为 level == 2 的按键提供双倍时间片以达到 100% 高亮)
        if (led1_level == 2 || led2_level == 2)
        {
            grp = 0;
            if (led1_level == 2)
            {
                grp |= LED_GRP_A;
                led1_subphase = 1;
                TH0 = (uint8_t)(T0_RELOAD_LED1_ON >> 8);
                TL0 = (uint8_t)(T0_RELOAD_LED1_ON & 0xFF);
            }
            if (led2_level == 2) grp |= LED_GRP_B;
            
            P2 = grp;
            IO14 = 0; // 选通 COM1
        }
        return;
    }
    else if (scan_phase == 2)
    {
        scan_phase = 3;
        // 相位 2：COM2 选通 (控制 LED3、LED4 50% 基础亮度)
        if (led4_level > 0 || led3_level > 0)
        {
            grp = 0;
            if (led4_level > 0) grp |= LED_GRP_A;
            if (led3_level > 0) grp |= LED_GRP_B;
            
            P2 = grp;
            IO17 = 0; // 选通 COM2 (开启 LED3/LED4 阴极)
        }
        return;
    }
    else if (scan_phase == 3)
    {
        scan_phase = 4;
        // 相位 3：COM2 高亮增强帧 (仅为 level == 2 的按键提供双倍时间片以达到 100% 高亮)
        if (led4_level == 2 || led3_level == 2)
        {
            grp = 0;
            if (led4_level == 2) grp |= LED_GRP_A;
            if (led3_level == 2) grp |= LED_GRP_B;
            
            P2 = grp;
            IO17 = 0; // 选通 COM2
        }
        return;
    }
    else if (scan_phase == 4)
    {
        scan_phase = 5;
        // 相位 4：COM_LED5 选通 (控制 LED5 帧 1)
        if (led5_level > 0)
        {
            P2 = 0xFF; // 全引脚输出高电平
            IO16 = 0;  // 选通点亮 LED5
        }
        return;
    }
    else if (scan_phase == 5)
    {
        scan_phase = 6;
        // 相位 5：COM_LED5 增强帧 (为开机状态 LED5 提供双倍时间片，达到 100% 满亮度)
        if (led5_level == 2)
        {
            P2 = 0xFF;
            IO16 = 0;
        }
        return;
    }
    else if (scan_phase == 6)
    {
        scan_phase = 7;
        // 相位 6：COM_DIGIT 选通 (控制 P1.5 数码管 帧 1)
        if (seg_on > 0 && flash_state)
        {
            if (seg_num == 1)
            {
                P2 = LED_SEG_1; // 0x18 (P2.4, P2.3 为高，P2.0, P2.1, P2.2, P2.6, P2.7 为低)
                IO15 = 0;       // 选通数码管 (P1.5 输出低电平)
            }
            else if (seg_num == 2)
            {
                P2 = LED_SEG_2; // 0xCD (P2.3, P2.0, P2.2, P2.7, P2.6 为高，P2.1, P2.4 为低)
                IO15 = 0;       // 选通数码管 (P1.5 输出低电平)
            }
            else if (seg_num == 3)
            {
                P2 = LED_SEG_3; // 0x5D (P2.3, P2.0, P2.2, P2.4, P2.6 为高，P2.1, P2.7 为低)
                IO15 = 0;       // 选通数码管 (P1.5 输出低电平)
            }
            else if (seg_num == 4)
            {
                P2 = LED_SEG_4; // 0x5A (P2.1, P2.3, P2.4, P2.6 为高，P2.0, P2.2, P2.7 为低不导通)
                IO15 = 0;       // 选通数码管 (P1.5 输出低电平)
            }
            else if (seg_num == 5)
            {
                P2 = LED_SEG_5; // 0x57 (P2.0, P2.1, P2.2, P2.4, P2.6 为高，P2.3, P2.7 为低不导通)
                IO15 = 0;       // 选通数码管 (P1.5 输出低电平)
            }
            else if (seg_num == 6)
            {
                P2 = LED_SEG_6; // 0xD7 (P2.0, P2.1, P2.2, P2.4, P2.6, P2.7 为高，P2.3 为低不导通)
                IO15 = 0;       // 选通数码管 (P1.5 输出低电平)
            }
            else if (seg_num == 7)
            {
                P2 = LED_SEG_7; // 0x1E (P2.1, P2.2, P2.3, P2.4 为高，P2.0, P2.6, P2.7 为低不导通)
                IO15 = 0;       // 选通数码管 (P1.5 输出低电平)
            }
            else if (seg_num == 8)
            {
                P2 = LED_SEG_8; // 0xDF (P2.0, P2.1, P2.2, P2.4, P2.3, P2.6, P2.7 为高电平，P1.5 为低电平显示数字8)
                IO15 = 0;       // 选通数码管 (P1.5 输出低电平)
            }
            else if (seg_num == 9)
            {
                // 【关键保护】：P2 原子更新为 0x5F (P2.0, P2.1, P2.2, P2.4, P2.3, P2.6 为高电平，P2.7, P2.5 为低电平)
                // 此时 P2.7 已经严格为 0V，再拉低 P1.5 (0V)，阳极(P2.7)与阴极(P1.5)压差为 0V，该 LED 绝对不会导通！
                P2 = LED_SEG_9; // 0x5F
                IO15 = 0;       // 选通数码管 (P1.5 输出低电平)
            }
            else
            {
                P2 = LED_SEG_0; // 0x9F (P2.3, P2.0, P2.1, P2.2, P2.4, P2.7 为高，P2.6 为低)
                IO15 = 0;       // 选通数码管 (P1.5 输出低电平)
            }
        }
        else
        {
            IO15 = 1; // 截止数码管 (闪烁灭相 或 关机)
        }
        return;
    }
    else // scan_phase == 7
    {
        scan_phase = 0;
        // 相位 7：数码管柔和模式 (关闭增强帧，仅由相位 6 单时间片驱动，占空比 12.5%)
        // 彻底消除白光 LED 强眩光，使数字 0 中间暗段清晰分明，不再发生眩光漏光
        IO15 = 1; // 数码管截止
        return;
    }
}

/* ========================== LED1 控制 ========================== */
void KEY_LED1_ON(void)
{
    led1_level = 2;
}

void KEY_LED1_OFF(void)
{
    led1_level = 0;
}

/* ========================== LED2 控制 ========================== */
void KEY_LED2_ON(void)
{
    led2_level = 2;
}

void KEY_LED2_OFF(void)
{
    led2_level = 0;
}

/* ========================== LED3 控制 ========================== */
void KEY_LED3_ON(void)
{
    led3_level = 2;
}

void KEY_LED3_OFF(void)
{
    led3_level = 0;
}

/* ========================== LED4 控制 ========================== */
void KEY_LED4_ON(void)
{
    led4_level = 2;
}

void KEY_LED4_OFF(void)
{
    led4_level = 0;
}

/* ========================== LED5 控制 ========================== */
void KEY_LED5_ON(void)
{
    led5_level = 2;
}

void KEY_LED5_OFF(void)
{
    led5_level = 0;
}

/* ========================== 全局控制 ========================== */
// 全部 LED 亮 (50% 亮度)
void KEY_LED_ALL_ON(void)
{
    led1_level = 1;
    led2_level = 1;
    led3_level = 1;
    led4_level = 1;
    led5_level = 1;
}

// 全部 LED 与数码管灭
void KEY_LED_ALL_OFF(void)
{
    led1_level = 0;
    led2_level = 0;
    led3_level = 0;
    led4_level = 0;
    led5_level = 0;
    seg_on = 0;
    seg_flash_en = 0;
    GPIO_WriteLow(GPIO2, GPIO_PIN_ALL);
    IO14 = 1; // 截止 COM1
    IO17 = 1; // 截止 COM2
    IO15 = 1; // 截止 数码管 (COM_DIGIT)
    IO16 = 1; // 截止 LED5 (COM_LED5)
}


