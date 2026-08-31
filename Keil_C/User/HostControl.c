#include "HostControl.h"
#include "LED.h"

// 仿真观测变量 (逻辑分析仪直接添加 P51 或 g_p51_out 即可查看波形)
volatile bit g_p51_out = 0;

#define SET_P51_HIGH()          do { P51 = 1; g_p51_out = 1; } while(0)
#define SET_P51_LOW()           do { P51 = 0; g_p51_out = 0; } while(0)

/* ==============================================================================
 * 1. PWM 时序参数精准配置 (规格要求)
 * - 基础/窄脉冲高电平: 752 us
 * - 引导头长低电平: 6.754 ms (6754 us)
 * - 宽信号高电平 (逻辑 1): 1.500 ms (1500 us) + 752 us 低电平 (位周期 2.252 ms)
 * - 窄信号高电平 (逻辑 0): 0.752 ms (752 us) + 1500 us 低电平 (位周期 2.252 ms)
 * - 结束脉冲高电平: 752 us
 * - 每帧总长度: 80.308 ms
 * - 帧头间隔周期: 120.000 ms (帧间空闲低电平 39.692 ms)
 * ============================================================================== */
#define T_BASE          752     // 基础窄脉冲高电平延时 (752us)

// 引导头参数
#define T_SYNC_HIGH     752     // 引导头高电平延时 (752us)
#define T_SYNC_LOW      6754    // 引导头长低电平延时 (6.754ms)

// 宽脉冲参数 (逻辑 1: 1.500ms 高 + 0.752ms 低, 单 bit 周期 2.252ms)
#define T_WIDE_HIGH     1500    // 宽信号高电平 (1.500ms)
#define T_WIDE_LOW      752     // 宽信号低电平 (752us)

// 窄脉冲参数 (逻辑 0: 0.752ms 高 + 1.500ms 低, 单 bit 周期 2.252ms)
#define T_NARROW_HIGH   752     // 窄信号高电平 (752us)
#define T_NARROW_LOW    1500    // 窄信号低电平 (1500us)

// 帧间空闲间隔 (39.692ms，使帧头间隔严格等于 120.000ms)
#define T_FRAME_GAP     39692   // 帧间低电平延时 (39.692ms)

/* ==============================================================================
 * 【第 1 部分】：基础发位函数与底层发送引擎
 * ============================================================================== */
/**
  * @brief  发送 1 个宽脉冲 (逻辑 1: 1.500ms 高 + 0.752ms 低, 总周期 2.252ms)
  */
void PWM_SendWide(void) 
{
    SET_P51_HIGH();
    Delay_us(T_WIDE_HIGH);
    SET_P51_LOW();
    Delay_us(T_WIDE_LOW);
}

/**
  * @brief  发送 1 个窄脉冲 (逻辑 0: 0.752ms 高 + 1.500ms 低, 总周期 2.252ms)
  */
void PWM_SendNarrow(void) 
{
    SET_P51_HIGH();
    Delay_us(T_NARROW_HIGH);
    SET_P51_LOW();
    Delay_us(T_NARROW_LOW);
}

/**
  * @brief  发送引导同步头 (0.752ms 高 + 6.754ms 长低电平)
  */
void PWM_SendSync(void) 
{
    SET_P51_HIGH();
    Delay_us(T_SYNC_HIGH);
    SET_P51_LOW();
    Delay_us(T_SYNC_LOW);
}

/**
  * @brief  发送 1 个字节 (LSB First 低位先发, 1发宽, 0发窄)
  */
static void PWM_SendByte(uint8_t byte_val) 
{
    uint8_t i;
    for (i = 0; i < 8; i++) 
    {
        if (byte_val & 0x01) 
        {
            PWM_SendWide();   // 逻辑 1: 发宽脉冲
        } 
        else 
        {
            PWM_SendNarrow(); // 逻辑 0: 发窄脉冲
        }
        byte_val >>= 1;
    }
}

/**
  * @brief  通用发送 4 字节数据帧 (带引导头与结束脉冲, 帧长 80.308ms)
  */
void PWM_SendFrame(uint8_t b1, uint8_t b2, uint8_t b3, uint8_t b4) 
{
    EA = 0; // 关总中断，确保微秒级时序平滑纯净
    PWM_SendSync();
    PWM_SendByte(b1); // Byte 0
    PWM_SendByte(b2); // Byte 1
    PWM_SendByte(b3); // Byte 2
    PWM_SendByte(b4); // Byte 3
    SET_P51_HIGH();
    Delay_us(T_BASE);
    SET_P51_LOW();
    EA = 1;
}

/**
  * @brief  与示波器抓取脉冲序列 1:1 对应的显式发送函数 (关机/心跳)
  */
void Send_My_PWM_Waveform(void) 
{
    uint8_t i;
    EA = 0;
    PWM_SendSync();
    for (i = 0; i < 16; i++) { PWM_SendWide(); }
    PWM_SendNarrow();
    for (i = 0; i < 10; i++) { PWM_SendWide(); }
    for (i = 0; i < 3; i++) { PWM_SendNarrow(); }
    for (i = 0; i < 2; i++) { PWM_SendWide(); }
    SET_P51_HIGH();
    Delay_us(T_BASE);
    SET_P51_LOW();
    EA = 1;
}

/**
  * @brief  发送自定义开机 PWM 波形
  */
void Send_My_PWM_Waveform_on(void) 
{
    uint8_t i;
    EA = 0;
    PWM_SendSync();
    for (i = 0; i < 16; i++) { PWM_SendWide(); }
    PWM_SendNarrow();
    for (i = 0; i < 3; i++) { PWM_SendWide(); }
    PWM_SendNarrow();
    for (i = 0; i < 6; i++) { PWM_SendWide(); }
    PWM_SendNarrow();
    for (i = 0; i < 2; i++) { PWM_SendWide(); }
    PWM_SendNarrow();
    PWM_SendWide();
    SET_P51_HIGH();
    Delay_us(T_BASE);
    SET_P51_LOW();
    EA = 1;
}

void OneWire_Send4Bytes(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3)
{
    PWM_SendFrame(b0, b1, b2, b3);
}

void OneWire_SendRawFrame(uint8_t user_code, uint8_t cmd_code)
{
    PWM_SendFrame(user_code, (uint8_t)(~user_code), cmd_code, (uint8_t)(~cmd_code));
}

/* ==============================================================================
 * 【第 2 部分】：系统基础控制波形（开关机、心跳、独立照明）
 * ============================================================================== */
// 照明开--新 (0xFF, 0xEF, 0xDE, 0x97)
void OneWire_SendLightOn(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEF, 0xDE, 0x97);
}

// 照明关 (恢复开机状态 0xFF, 0xFF, 0xEE, 0xB7)
void OneWire_SendLightOff(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0xEE, 0xB7);
}

// 上电初始心跳波形 (0xFF, 0xFF, 0xFE, 0xC7)
void OneWire_Sendinitial(void)
{
    OneWire_SetCurrentFrame(ONEWIRE_BYTE0, ONEWIRE_BYTE1, ONEWIRE_BYTE2, ONEWIRE_BYTE3);
}

// 开机波形--新 (0xFF, 0xFF, 0xEE, 0xB7)
void OneWire_SendPowerOn(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0xEE, 0xB7);
}

// 关机波形--新 (0xFF, 0xFF, 0xFE, 0xC7)
void OneWire_SendPowerOff(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0xFE, 0xC7);
}

/* ==============================================================================
 * 【第 3 部分】：基础风机档位波形（加/减风 1/2/3 档，无照明）
 * ============================================================================== */
// ----------------- 减风模式 -----------------
// 风机减风（3档）--新 (0xFF, 0xFE, 0xDE, 0xA6)
void OneWire_SendWindDown3(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0xDE, 0xA6);
}

// 风机减风（2档）--新 (0xFF, 0xFD, 0xCE, 0x95)
void OneWire_SendWindDown2(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0xCE, 0x95);
}

// 风机减风（1档）--新 (0xFF, 0xFC, 0xBE, 0x84)
void OneWire_SendWindDown1(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0xBE, 0x84);
}

// 取消风机减风（0挡位）--新 (0xFF, 0xFF, 0xAE, 0x77)
void OneWire_CancelWindDown(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0xAE, 0x77);
}

// ----------------- 加风模式 -----------------
// 风机加风（1挡位）--新 (0xFF, 0xFC, 0xDE, 0xA4)
void OneWire_SendWindUp1(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0xDE, 0xA4);
}

// 风机加风（2挡位）--新 (0xFF, 0xFD, 0xCE, 0x95)
void OneWire_SendWindUp2(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0xCE, 0x95);
}

// 风机加风（3挡位）--新 (0xFF, 0xFE, 0xBE, 0x86)
void OneWire_SendWindUp3(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0xBE, 0x86);
}

// 取消风机加风（0挡位）--新 (0xFF, 0xFF, 0xAE, 0x77)
void OneWire_CancelWindUp(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0xAE, 0x77);
}

/* ==============================================================================
 * 【第 4 部分】：风机档位 + 照明开启波形（无定时）
 * ============================================================================== */
// 加风 1 档 + 照明开 (0xFF, 0xEC, 0xCE, 0x84)
void OneWire_SendWindUp1_LightOn(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0xCE, 0x84);
}

// 加风 2 档 + 照明开 (0xFF, 0xED, 0xBE, 0x75)
void OneWire_SendWindUp2_LightOn(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0xBE, 0x75);
}

// 加风 3 档 + 照明开 (0xFF, 0xEE, 0xAE, 0x66)
void OneWire_SendWindUp3_LightOn(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0xAE, 0x66);
}

// 减风 3 档 + 照明开 (0xFF, 0xEE, 0xCE, 0x86)
void OneWire_SendWindDown3_LightOn(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0xCE, 0x86);
}

// 减风 2 档 + 照明开 (0xFF, 0xEE, 0xBE, 0x75)
void OneWire_SendWindDown2_LightOn(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0xBE, 0x75);
}

// 减风 1 档 + 照明开 (0xFF, 0xEC, 0xAE, 0x64)
void OneWire_SendWindDown1_LightOn(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0xAE, 0x64);
}

/* ==============================================================================
 * 【第 5 部分】：加风 1/2/3 档 + 照明开 + 定时 1~9 分钟波形
 * ============================================================================== */
// ----------------- 加风 1 档 + 照明开 + 定时 1~9 分钟 -----------------
// 加风 1 档 + 照明开 + 定时 9 分钟 (0xFF, 0xEC, 0xAE, 0x64)
void OneWire_SendWindUp1_LightOn_9min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0xAE, 0x64);
}
// 加风 1 档 + 照明开 + 定时 8 分钟 (0xFF, 0xEC, 0x9E, 0x54)
void OneWire_SendWindUp1_LightOn_8min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x9E, 0x54);
}
// 加风 1 档 + 照明开 + 定时 7 分钟 (0xFF, 0xEC, 0x8E, 0x44)
void OneWire_SendWindUp1_LightOn_7min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x8E, 0x44);
}
// 加风 1 档 + 照明开 + 定时 6 分钟 (0xFF, 0xEC, 0x7E, 0x34)
void OneWire_SendWindUp1_LightOn_6min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x7E, 0x34);
}
// 加风 1 档 + 照明开 + 定时 5 分钟 (0xFF, 0xEC, 0x6E, 0x24)
void OneWire_SendWindUp1_LightOn_5min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x6E, 0x24);
}
// 加风 1 档 + 照明开 + 定时 4 分钟 (0xFF, 0xEC, 0x5E, 0x14)
void OneWire_SendWindUp1_LightOn_4min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x5E, 0x14);
}
// 加风 1 档 + 照明开 + 定时 3 分钟 (0xFF, 0xEC, 0x4E, 0x04)
void OneWire_SendWindUp1_LightOn_3min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x4E, 0x04);
}
// 加风 1 档 + 照明开 + 定时 2 分钟 (0xFF, 0xEC, 0x3E, 0xF4)
void OneWire_SendWindUp1_LightOn_2min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x3E, 0xF4);
}
// 加风 1 档 + 照明开 + 定时 1 分钟 (0xFF, 0xEC, 0x2E, 0xE4)
void OneWire_SendWindUp1_LightOn_1min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x2E, 0xE4);
}

// ----------------- 加风 2 档 + 照明开 + 定时 1~9 分钟 -----------------
// 加风 2 档 + 照明开 + 定时 9 分钟 (0xFF, 0xED, 0x9E, 0x55)
void OneWire_SendWindUp2_LightOn_9min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x9E, 0x55);
}
// 加风 2 档 + 照明开 + 定时 8 分钟 (0xFF, 0xED, 0x8E, 0x45)
void OneWire_SendWindUp2_LightOn_8min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x8E, 0x45);
}
// 加风 2 档 + 照明开 + 定时 7 分钟 (0xFF, 0xED, 0x7E, 0x35)
void OneWire_SendWindUp2_LightOn_7min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x7E, 0x35);
}
// 加风 2 档 + 照明开 + 定时 6 分钟 (0xFF, 0xED, 0x6E, 0x25)
void OneWire_SendWindUp2_LightOn_6min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x6E, 0x25);
}
// 加风 2 档 + 照明开 + 定时 5 分钟 (0xFF, 0xED, 0x5E, 0x15)
void OneWire_SendWindUp2_LightOn_5min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x5E, 0x15);
}
// 加风 2 档 + 照明开 + 定时 4 分钟 (0xFF, 0xED, 0x4E, 0x05)
void OneWire_SendWindUp2_LightOn_4min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x4E, 0x05);
}
// 加风 2 档 + 照明开 + 定时 3 分钟 (0xFF, 0xED, 0x3E, 0xF5)
void OneWire_SendWindUp2_LightOn_3min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x3E, 0xF5);
}
// 加风 2 档 + 照明开 + 定时 2 分钟 (0xFF, 0xED, 0x2E, 0xE5)
void OneWire_SendWindUp2_LightOn_2min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x2E, 0xE5);
}
// 加风 2 档 + 照明开 + 定时 1 分钟 (0xFF, 0xED, 0x1E, 0xD5)
void OneWire_SendWindUp2_LightOn_1min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x1E, 0xD5);
}

// ----------------- 加风 3 档 + 照明开 + 定时 1~9 分钟 -----------------
// 加风 3 档 + 照明开 + 定时 9 分钟 (0xFF, 0xEE, 0x8E, 0x46)
void OneWire_SendWindUp3_LightOn_9min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x8E, 0x46);
}
// 加风 3 档 + 照明开 + 定时 8 分钟 (0xFF, 0xEE, 0x7E, 0x36)
void OneWire_SendWindUp3_LightOn_8min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x7E, 0x36);
}
// 加风 3 档 + 照明开 + 定时 7 分钟 (0xFF, 0xEE, 0x6E, 0x26)
void OneWire_SendWindUp3_LightOn_7min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x6E, 0x26);
}
// 加风 3 档 + 照明开 + 定时 6 分钟 (0xFF, 0xEE, 0x5E, 0x16)
void OneWire_SendWindUp3_LightOn_6min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x5E, 0x16);
}
// 加风 3 档 + 照明开 + 定时 5 分钟 (0xFF, 0xEE, 0x4E, 0x06)
void OneWire_SendWindUp3_LightOn_5min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x4E, 0x06);
}
// 加风 3 档 + 照明开 + 定时 4 分钟 (0xFF, 0xEE, 0x3E, 0xF6)
void OneWire_SendWindUp3_LightOn_4min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x3E, 0xF6);
}
// 加风 3 档 + 照明开 + 定时 3 分钟 (0xFF, 0xEE, 0x2E, 0xE6)
void OneWire_SendWindUp3_LightOn_3min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x2E, 0xE6);
}
// 加风 3 档 + 照明开 + 定时 2 分钟 (0xFF, 0xEE, 0x1E, 0xD6)
void OneWire_SendWindUp3_LightOn_2min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x1E, 0xD6);
}
// 加风 3 档 + 照明开 + 定时 1 分钟 (0xFF, 0xEE, 0x0E, 0xC6)
void OneWire_SendWindUp3_LightOn_1min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x0E, 0xC6);
}

/* ==============================================================================
 * 【第 6 部分】：减风 1/2/3 档 + 照明开 + 定时 1~9 分钟波形
 * ============================================================================== */
// ----------------- 减风 3 档 + 照明开 + 定时 1~9 分钟 -----------------
// 减风 3 档 + 照明开 + 定时 9 分钟 (0xFF, 0xEE, 0xAE, 0x66)
void OneWire_SendWindDown3_LightOn_9min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0xAE, 0x66);
}
// 减风 3 档 + 照明开 + 定时 8 分钟 (0xFF, 0xEE, 0x9E, 0x56)
void OneWire_SendWindDown3_LightOn_8min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x9E, 0x56);
}
// 减风 3 档 + 照明开 + 定时 7 分钟 (0xFF, 0xEE, 0x8E, 0x46)
void OneWire_SendWindDown3_LightOn_7min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x8E, 0x46);
}
// 减风 3 档 + 照明开 + 定时 6 分钟 (0xFF, 0xEE, 0x7E, 0x36)
void OneWire_SendWindDown3_LightOn_6min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x7E, 0x36);
}
// 减风 3 档 + 照明开 + 定时 5 分钟 (0xFF, 0xEE, 0x6E, 0x26)
void OneWire_SendWindDown3_LightOn_5min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x6E, 0x26);
}
// 减风 3 档 + 照明开 + 定时 4 分钟 (0xFF, 0xEE, 0x5E, 0x16)
void OneWire_SendWindDown3_LightOn_4min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x5E, 0x16);
}
// 减风 3 档 + 照明开 + 定时 3 分钟 (0xFF, 0xEE, 0x4E, 0x06)
void OneWire_SendWindDown3_LightOn_3min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x4E, 0x06);
}
// 减风 3 档 + 照明开 + 定时 2 分钟 (0xFF, 0xEE, 0x3E, 0xF6)
void OneWire_SendWindDown3_LightOn_2min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x3E, 0xF6);
}
// 减风 3 档 + 照明开 + 定时 1 分钟 (0xFF, 0xEE, 0x2E, 0xE6)
void OneWire_SendWindDown3_LightOn_1min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEE, 0x2E, 0xE6);
}

// ----------------- 减风 2 档 + 照明开 + 定时 1~9 分钟 -----------------
// 减风 2 档 + 照明开 + 定时 9 分钟 (0xFF, 0xED, 0x9E, 0x55)
void OneWire_SendWindDown2_LightOn_9min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x9E, 0x55);
}
// 减风 2 档 + 照明开 + 定时 8 分钟 (0xFF, 0xED, 0x8E, 0x45)
void OneWire_SendWindDown2_LightOn_8min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x8E, 0x45);
}
// 减风 2 档 + 照明开 + 定时 7 分钟 (0xFF, 0xED, 0x7E, 0x35)
void OneWire_SendWindDown2_LightOn_7min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x7E, 0x35);
}
// 减风 2 档 + 照明开 + 定时 6 分钟 (0xFF, 0xED, 0x6E, 0x25)
void OneWire_SendWindDown2_LightOn_6min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x6E, 0x25);
}
// 减风 2 档 + 照明开 + 定时 5 分钟 (0xFF, 0xED, 0x5E, 0x15)
void OneWire_SendWindDown2_LightOn_5min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x5E, 0x15);
}
// 减风 2 档 + 照明开 + 定时 4 分钟 (0xFF, 0xED, 0x4E, 0x05)
void OneWire_SendWindDown2_LightOn_4min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x4E, 0x05);
}
// 减风 2 档 + 照明开 + 定时 3 分钟 (0xFF, 0xED, 0x3E, 0xF5)
void OneWire_SendWindDown2_LightOn_3min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x3E, 0xF5);
}
// 减风 2 档 + 照明开 + 定时 2 分钟 (0xFF, 0xED, 0x2E, 0xE5)
void OneWire_SendWindDown2_LightOn_2min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x2E, 0xE5);
}
// 减风 2 档 + 照明开 + 定时 1 分钟 (0xFF, 0xED, 0x1E, 0xD5)
void OneWire_SendWindDown2_LightOn_1min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xED, 0x1E, 0xD5);
}

// ----------------- 减风 1 档 + 照明开 + 定时 1~9 分钟 -----------------
// 减风 1 档 + 照明开 + 定时 9 分钟 (0xFF, 0xEC, 0x8E, 0x44)
void OneWire_SendWindDown1_LightOn_9min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x8E, 0x44);
}
// 减风 1 档 + 照明开 + 定时 8 分钟 (0xFF, 0xEC, 0x7E, 0x34)
void OneWire_SendWindDown1_LightOn_8min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x7E, 0x34);
}
// 减风 1 档 + 照明开 + 定时 7 分钟 (0xFF, 0xEC, 0x6E, 0x24)
void OneWire_SendWindDown1_LightOn_7min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x6E, 0x24);
}
// 减风 1 档 + 照明开 + 定时 6 分钟 (0xFF, 0xEC, 0x5E, 0x14)
void OneWire_SendWindDown1_LightOn_6min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x5E, 0x14);
}
// 减风 1 档 + 照明开 + 定时 5 分钟 (0xFF, 0xEC, 0x4E, 0x04)
void OneWire_SendWindDown1_LightOn_5min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x4E, 0x04);
}
// 减风 1 档 + 照明开 + 定时 4 分钟 (0xFF, 0xEC, 0x3E, 0xF4)
void OneWire_SendWindDown1_LightOn_4min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x3E, 0xF4);
}
// 减风 1 档 + 照明开 + 定时 3 分钟 (0xFF, 0xEC, 0x2E, 0xE4)
void OneWire_SendWindDown1_LightOn_3min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x2E, 0xE4);
}
// 减风 1 档 + 照明开 + 定时 2 分钟 (0xFF, 0xEC, 0x1E, 0xD4)
void OneWire_SendWindDown1_LightOn_2min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x1E, 0xD4);
}
// 减风 1 档 + 照明开 + 定时 1 分钟 (0xFF, 0xEC, 0x0E, 0xC4)
void OneWire_SendWindDown1_LightOn_1min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xEC, 0x0E, 0xC4);
}

/* ==============================================================================
 * 【第 7 部分】：延时模式：3 秒设置/调整期间波形（无照明）
 * ============================================================================== */
// ==================== 减风 3 档：3 秒调整/设置期间波形 ====================
// 进入延时模式 / 调整延时时间（减风 3 档 9 分钟设置期）
void OneWire_SendDelayMode_ENTER(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0xCE, 0x96);
}
void OneWire_SendDelayMode_ENTER_sub3_9min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0xCE, 0x96);
}
// 调整延时时间（减风 3 档 8 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub3_8min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0xBE, 0x86);
}
// 调整延时时间（减风 3 档 7 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub3_7min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0xAE, 0x76);
}
// 调整延时时间（减风 3 档 6 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub3_6min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x9E, 0x66);
}
// 调整延时时间（减风 3 档 5 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub3_5min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x8E, 0x56);
}
// 调整延时时间（减风 3 档 4 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub3_4min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x7E, 0x46);
}
// 调整延时时间（减风 3 档 3 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub3_3min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x6E, 0x36);
}
// 调整延时时间（减风 3 档 2 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub3_2min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x5E, 0x26);
}
// 调整延时时间（减风 3 档 1 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub3_1min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x4E, 0x16);
}

// ==================== 减风 2 档：3 秒调整/设置期间波形 ====================
// 进入延时模式 / 调整延时时间（减风 2 档 9 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub2_9min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0xBE, 0x85);
}
// 调整延时时间（减风 2 档 8 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub2_8min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0xAE, 0x75);
}
// 调整延时时间（减风 2 档 7 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub2_7min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x9E, 0x65);
}
// 调整延时时间（减风 2 档 6 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub2_6min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x8E, 0x55);
}
// 调整延时时间（减风 2 档 5 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub2_5min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x7E, 0x45);
}
// 调整延时时间（减风 2 档 4 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub2_4min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x6E, 0x35);
}
// 调整延时时间（减风 2 档 3 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub2_3min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x5E, 0x25);
}
// 调整延时时间（减风 2 档 2 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub2_2min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x4E, 0x15);
}
// 调整延时时间（减风 2 档 1 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub2_1min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x3E, 0x05);
}

// ==================== 减风 1 档：3 秒调整/设置期间波形 ====================
// 进入延时模式 / 调整延时时间（减风 1 档 9 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub1_9min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0xAE, 0x74);
}
// 调整延时时间（减风 1 档 8 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub1_8min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x9E, 0x64);
}
// 调整延时时间（减风 1 档 7 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub1_7min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x8E, 0x54);
}
// 调整延时时间（减风 1 档 6 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub1_6min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x7E, 0x44);
}
// 调整延时时间（减风 1 档 5 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub1_5min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x6E, 0x34);
}
// 调整延时时间（减风 1 档 4 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub1_4min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x5E, 0x24);
}
// 调整延时时间（减风 1 档 3 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub1_3min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x4E, 0x14);
}
// 调整延时时间（减风 1 档 2 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub1_2min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x3E, 0x04);
}
// 调整延时时间（减风 1 档 1 分钟设置期）
void OneWire_SendDelayMode_ENTER_sub1_1min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x2E, 0xF4);
}

// ==================== 加风 1 档：3 秒设置/倒计时波形 ====================
// 延时模式（风机加档 1 档定时 9 分钟）
void OneWire_SendDelayMode_add1_9min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0xBE, 0x84);
}
// 延时模式（风机加档 1 档定时 1 分钟）
void OneWire_SendDelayMode_add1_1min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x9E, 0x64);
}
// 延时模式（风机加档 1 档定时 2 分钟）
void OneWire_SendDelayMode_add1_2min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x8E, 0x54);
}
// 延时模式（风机加档 1 档定时 3 分钟）
void OneWire_SendDelayMode_add1_3min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x7E, 0x44);
}
// 延时模式（风机加档 1 档定时 4 分钟）
void OneWire_SendDelayMode_add1_4min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x6E, 0x34);
}
// 延时模式（风机加档 1 档定时 5 分钟）
void OneWire_SendDelayMode_add1_5min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x5E, 0x24);
}
// 延时模式（风机加档 1 档定时 6 分钟）
void OneWire_SendDelayMode_add1_6min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x4E, 0x14);
}
// 延时模式（风机加档 1 档定时 7 分钟）
void OneWire_SendDelayMode_add1_7min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x3E, 0x04);
}
// 延时模式（风机加档 1 档定时 8 分钟）
void OneWire_SendDelayMode_add1_8min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x2E, 0xF4);
}

// ==================== 加风 2 档：3 秒设置/倒计时波形 ====================
// 延时模式（风机加档 2 档定时 9 分钟）
void OneWire_SendDelayMode_add2_9min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0xAE, 0x75);
}
// 延时模式（风机加档 2 档定时 8 分钟）
void OneWire_SendDelayMode_add2_8min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x1E, 0xE5);
}
// 延时模式（风机加档 2 档定时 7 分钟）
void OneWire_SendDelayMode_add2_7min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x2E, 0xF5);
}
// 延时模式（风机加档 2 档定时 6 分钟）
void OneWire_SendDelayMode_add2_6min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x3E, 0x05);
}
// 延时模式（风机加档 2 档定时 5 分钟）
void OneWire_SendDelayMode_add2_5min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x4E, 0x15);
}
// 延时模式（风机加档 2 档定时 4 分钟）
void OneWire_SendDelayMode_add2_4min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x5E, 0x25);
}
// 延时模式（风机加档 2 档定时 3 分钟）
void OneWire_SendDelayMode_add2_3min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x6E, 0x35);
}
// 延时模式（风机加档 2 档定时 2 分钟）
void OneWire_SendDelayMode_add2_2min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x7E, 0x45);
}
// 延时模式（风机加档 2 档定时 1 分钟）
void OneWire_SendDelayMode_add2_1min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0xEE, 0xB5);
}

// ==================== 加风 3 档：3 秒设置/倒计时波形 ====================
// 延时模式（风机加档 3 档定时 9 分钟）
void OneWire_SendDelayMode_add3_9min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x9E, 0x66);
}
// 延时模式（风机加档 3 档定时 8 分钟）
void OneWire_SendDelayMode_add3_8min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x0E, 0xD6);
}
// 延时模式（风机加档 3 档定时 7 分钟）
void OneWire_SendDelayMode_add3_7min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x1E, 0xE6);
}
// 延时模式（风机加档 3 档定时 6 分钟）
void OneWire_SendDelayMode_add3_6min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x2E, 0xF6);
}
// 延时模式（风机加档 3 档定时 5 分钟）
void OneWire_SendDelayMode_add3_5min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x3E, 0x06);
}
// 延时模式（风机加档 3 档定时 4 分钟）
void OneWire_SendDelayMode_add3_4min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x4E, 0x16);
}
// 延时模式（风机加档 3 档定时 3 分钟）
void OneWire_SendDelayMode_add3_3min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x5E, 0x26);
}
// 延时模式（风机加档 3 档定时 2 分钟）
void OneWire_SendDelayMode_add3_2min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x6E, 0x36);
}
// 延时模式（风机加档 3 档定时 1 分钟）
void OneWire_SendDelayMode_add3_1min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x7E, 0x46);
}

/* ==============================================================================
 * 【第 8 部分】：延时模式：倒计时确认生效波形（无照明）
 * ============================================================================== */
// ==================== 减风 3 档：确认生效后 / 倒计时波形 ====================
// 延时模式（风机减档 3 档定时 9 分钟确认）
void OneWire_SendDelayMode_9min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0xBE, 0x86);
}
// 延时模式（风机减档 3 档定时 8 分钟确认）
void OneWire_SendDelayMode_8min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0xAE, 0x76);
}
// 延时模式（风机减档 3 档定时 7 分钟确认）
void OneWire_SendDelayMode_7min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x9E, 0x66);
}
// 延时模式（风机减档 3 档定时 6 分钟确认）
void OneWire_SendDelayMode_6min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x8E, 0x56);
}
// 延时模式（风机减档 3 档定时 5 分钟）
void OneWire_SendDelayMode_5min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x7E, 0x46);
}
// 延时模式（风机减档 3 档定时 4 分钟）
void OneWire_SendDelayMode_4min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x6E, 0x36);
}
// 延时模式（风机减档 3 档定时 3 分钟）
void OneWire_SendDelayMode_3min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x5E, 0x26);
}
// 延时模式（风机减档 3 档定时 2 分钟）
void OneWire_SendDelayMode_2min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x4E, 0x16);
}
// 延时模式（风机减档 3 档定时 1 分钟）
void OneWire_SendDelayMode_1min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFE, 0x3E, 0x06);
}
// 退出延时模式（风机加挡 3 档定时 1 分钟）
void OneWire_SendDelayMode_Exit(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x2E, 0xF7);
}

// ==================== 减风 2 档：确认生效后 / 倒计时波形 ====================
// 延时模式（风机减档 2 档定时 1 分钟）
void OneWire_SendDelayMode2_1min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x2E, 0xF5);
}
// 延时模式（风机减档 2 档定时 2 分钟）
void OneWire_SendDelayMode2_2min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x3E, 0x05);
}
// 延时模式（风机减档 2 档定时 3 分钟）
void OneWire_SendDelayMode2_3min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x4E, 0x15);
}
// 延时模式（风机减档 2 档定时 4 分钟）
void OneWire_SendDelayMode2_4min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x5E, 0x25);
}
// 延时模式（风机减档 2 档定时 5 分钟）
void OneWire_SendDelayMode2_5min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x6E, 0x35);
}
// 延时模式（风机减档 2 档定时 6 分钟）
void OneWire_SendDelayMode2_6min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x7E, 0x45);
}
// 延时模式（风机减档 2 档定时 7 分钟）
void OneWire_SendDelayMode2_7min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x8E, 0x55);
}
// 延时模式（风机减档 2 档定时 8 分钟）
void OneWire_SendDelayMode2_8min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0x9E, 0x65);
}
// 延时模式（风机减档 2 档定时 9 分钟）
void OneWire_SendDelayMode2_9min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFD, 0xAE, 0x75);
}

// ==================== 减风 1 档：确认生效后 / 倒计时波形 ====================
// 延时模式（风机减档 1 档定时 9 分钟）
void OneWire_SendDelayMode1_9min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x9E, 0x64);
}
// 延时模式（风机减档 1 档定时 8 分钟）
void OneWire_SendDelayMode1_8min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x8E, 0x54);
}
// 延时模式（风机减档 1 档定时 7 分钟）
void OneWire_SendDelayMode1_7min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x7E, 0x44);
}
// 延时模式（风机减档 1 档定时 6 分钟）
void OneWire_SendDelayMode1_6min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x6E, 0x34);
}
// 延时模式（风机减档 1 档定时 5 分钟）
void OneWire_SendDelayMode1_5min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x5E, 0x24);
}
// 延时模式（风机减档 1 档定时 4 分钟）
void OneWire_SendDelayMode1_4min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x4E, 0x14);
}
// 延时模式（风机减档 1 档定时 3 分钟）
void OneWire_SendDelayMode1_3min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x3E, 0x04);
}
// 延时模式（风机减档 1 档定时 2 分钟）
void OneWire_SendDelayMode1_2min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x2E, 0xF4);
}
// 延时模式（风机减档 1 档定时 1 分钟）
void OneWire_SendDelayMode1_1min(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFC, 0x1E, 0xE4);
}

/* ==============================================================================
 * 【第 9 部分】：延时退出 / 倒计时结束波形（无照明）
 * ============================================================================== */
// ==================== 加风 1 档：退出确认生效后 / 倒计时结束波形 ====================
// 退出延时模式（加风 1 档 1 分钟结束波形）
void OneWire_SendDelayMode1_1min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x2E, 0xF7);
}
// 退出延时模式（加风 1 档 2 分钟结束波形）
void OneWire_SendDelayMode1_2min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x3E, 0x07);
}
// 退出延时模式（加风 1 档 3 分钟结束波形）
void OneWire_SendDelayMode1_3min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x4E, 0x17);
}
// 退出延时模式（加风 1 档 4 分钟结束波形）
void OneWire_SendDelayMode1_4min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x5E, 0x27);
}
// 退出延时模式（加风 1 档 5 分钟结束波形）
void OneWire_SendDelayMode1_5min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x6E, 0x37);
}
// 退出延时模式（加风 1 档 6 分钟结束波形）
void OneWire_SendDelayMode1_6min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x7E, 0x47);
}
// 退出延时模式（加风 1 档 7 分钟结束波形）
void OneWire_SendDelayMode1_7min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x8E, 0x57);
}
// 退出延时模式（加风 1 档 8 分钟结束波形）
void OneWire_SendDelayMode1_8min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x9E, 0x67);
}
// 退出延时模式（加风 1 档 9 分钟结束波形）
void OneWire_SendDelayMode1_9min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0xAE, 0x77);
}

// ==================== 加风 2 档：退出确认生效后 / 倒计时结束波形 ====================
// 退出延时模式（加风 2 档 1 分钟结束波形）
void OneWire_SendDelayMode2_1min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x1E, 0xE7);
}
// 退出延时模式（加风 2 档 2 分钟结束波形）
void OneWire_SendDelayMode2_2min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x2E, 0xF7);
}
// 退出延时模式（加风 2 档 3 分钟结束波形）
void OneWire_SendDelayMode2_3min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x3E, 0x07);
}
// 退出延时模式（加风 2 档 4 分钟结束波形）
void OneWire_SendDelayMode2_4min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x4E, 0x17);
}
// 退出延时模式（加风 2 档 5 分钟结束波形）
void OneWire_SendDelayMode2_5min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x5E, 0x27);
}
// 退出延时模式（加风 2 档 6 分钟结束波形）
void OneWire_SendDelayMode2_6min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x6E, 0x37);
}
// 退出延时模式（加风 2 档 7 分钟结束波形）
void OneWire_SendDelayMode2_7min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x7E, 0x47);
}
// 退出延时模式（加风 2 档 8 分钟结束波形）
void OneWire_SendDelayMode2_8min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x8E, 0x57);
}
// 退出延时模式（加风 2 档 9 分钟结束波形）
void OneWire_SendDelayMode2_9min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x9E, 0x67);
}

// ==================== 加风 3 档：退出确认生效后 / 倒计时结束波形 ====================
// 退出延时模式（加风 3 档 1 分钟结束波形）
void OneWire_SendDelayMode3_1min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x0E, 0xD7);
}
// 退出延时模式（加风 3 档 2 分钟结束波形）
void OneWire_SendDelayMode3_2min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x1E, 0xE7);
}
// 退出延时模式（加风 3 档 3 分钟结束波形）
void OneWire_SendDelayMode3_3min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x2E, 0xF7);
}
// 退出延时模式（加风 3 档 4 分钟结束波形）
void OneWire_SendDelayMode3_4min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x3E, 0x07);
}
// 退出延时模式（加风 3 档 5 分钟结束波形）
void OneWire_SendDelayMode3_5min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x4E, 0x17);
}
// 退出延时模式（加风 3 档 6 分钟结束波形）
void OneWire_SendDelayMode3_6min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x5E, 0x27);
}
// 退出延时模式（加风 3 档 7 分钟结束波形）
void OneWire_SendDelayMode3_7min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x6E, 0x37);
}
// 退出延时模式（加风 3 档 8 分钟结束波形）
void OneWire_SendDelayMode3_8min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x7E, 0x47);
}
// 退出延时模式（加风 3 档 9 分钟结束波形）
void OneWire_SendDelayMode3_9min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x8E, 0x57);
}

// ----------------- 减风 1/2/3 档：退出离散备用接口 -----------------
// 退出延时模式（减风 1 档 1~9 分钟结束波形）
void OneWire_SendDelayMode1_1min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x0E, 0xD7); }
void OneWire_SendDelayMode1_2min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x1E, 0xE7); }
void OneWire_SendDelayMode1_3min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x2E, 0xF7); }
void OneWire_SendDelayMode1_4min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x3E, 0x07); }
void OneWire_SendDelayMode1_5min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x4E, 0x17); }
void OneWire_SendDelayMode1_6min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x5E, 0x27); }
void OneWire_SendDelayMode1_7min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x6E, 0x37); }
void OneWire_SendDelayMode1_8min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x7E, 0x47); }
void OneWire_SendDelayMode1_9min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x8E, 0x57); }

// 退出延时模式（减风 2 档 1~9 分钟结束波形）
void OneWire_SendDelayMode2_1min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x1E, 0xE7); }
void OneWire_SendDelayMode2_2min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x2E, 0xF7); }
void OneWire_SendDelayMode2_3min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x3E, 0x07); }
void OneWire_SendDelayMode2_4min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x4E, 0x17); }
void OneWire_SendDelayMode2_5min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x5E, 0x27); }
void OneWire_SendDelayMode2_6min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x6E, 0x37); }
void OneWire_SendDelayMode2_7min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x7E, 0x47); }
void OneWire_SendDelayMode2_8min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x8E, 0x57); }
void OneWire_SendDelayMode2_9min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x9E, 0x67); }

// 退出延时模式（减风 3 档 1~9 分钟结束波形）
void OneWire_SendDelayMode3_1min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x2E, 0xF7); }
void OneWire_SendDelayMode3_2min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x3E, 0x07); }
void OneWire_SendDelayMode3_3min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x4E, 0x17); }
void OneWire_SendDelayMode3_4min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x5E, 0x27); }
void OneWire_SendDelayMode3_5min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x6E, 0x37); }
void OneWire_SendDelayMode3_6min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x7E, 0x47); }
void OneWire_SendDelayMode3_7min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x8E, 0x57); }
void OneWire_SendDelayMode3_8min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0x9E, 0x67); }
void OneWire_SendDelayMode3_9min_end_sub(void) { OneWire_SetCurrentFrame(0xFF, 0xFF, 0xAE, 0x77); }

/* ==============================================================================
 * 【第 10 部分】：加档/减档 1/2/3 档 定时 + 照明开 退出波形接口
 * ============================================================================== */
// ----------------- 加风 1 档 + 照明开 + 定时 1~9 分钟 退出波形 -----------------
// 退出延时模式（加风 1 档定时 1 分钟 + 照明开 结束波形）
void OneWire_SendWindUp1_LightOn_1min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x1E, 0xE7);
}
// 退出延时模式（加风 1 档定时 2 分钟 + 照明开 结束波形）
void OneWire_SendWindUp1_LightOn_2min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x2E, 0xF7);
}
// 退出延时模式（加风 1 档定时 3 分钟 + 照明开 结束波形）
void OneWire_SendWindUp1_LightOn_3min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x3E, 0x07);
}
// 退出延时模式（加风 1 档定时 4 分钟 + 照明开 结束波形）
void OneWire_SendWindUp1_LightOn_4min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x4E, 0x17);
}
// 退出延时模式（加风 1 档定时 5 分钟 + 照明开 结束波形）
void OneWire_SendWindUp1_LightOn_5min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x5E, 0x27);
}
// 退出延时模式（加风 1 档定时 6 分钟 + 照明开 结束波形）
void OneWire_SendWindUp1_LightOn_6min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x6E, 0x37);
}
// 退出延时模式（加风 1 档定时 7 分钟 + 照明开 结束波形）
void OneWire_SendWindUp1_LightOn_7min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x7E, 0x47);
}
// 退出延时模式（加风 1 档定时 8 分钟 + 照明开 结束波形）
void OneWire_SendWindUp1_LightOn_8min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x8E, 0x57);
}
// 退出延时模式（加风 1 档定时 9 分钟 + 照明开 结束波形）
void OneWire_SendWindUp1_LightOn_9min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x9E, 0x67);
}

// ----------------- 加风 2 档 + 照明开 + 定时 1~9 分钟 退出波形 -----------------
// 退出延时模式（加风 2 档定时 1 分钟 + 照明开 结束波形）
void OneWire_SendWindUp2_LightOn_1min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x2E, 0xF7);
}
// 退出延时模式（加风 2 档定时 2 分钟 + 照明开 结束波形）
void OneWire_SendWindUp2_LightOn_2min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x1E, 0xE7);
}
// 退出延时模式（加风 2 档定时 3 分钟 + 照明开 结束波形）
void OneWire_SendWindUp2_LightOn_3min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x0E, 0xD7);
}
// 退出延时模式（加风 2 档定时 4 分钟 + 照明开 结束波形）
void OneWire_SendWindUp2_LightOn_4min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0xFE, 0xD7);
}
// 退出延时模式（加风 2 档定时 5 分钟 + 照明开 结束波形）
void OneWire_SendWindUp2_LightOn_5min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0xEE, 0xC7);
}
// 退出延时模式（加风 2 档定时 6 分钟 + 照明开 结束波形）
void OneWire_SendWindUp2_LightOn_6min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0xDE, 0xB7);
}
// 退出延时模式（加风 2 档定时 7 分钟 + 照明开 结束波形）
void OneWire_SendWindUp2_LightOn_7min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0xCE, 0xA7);
}
// 退出延时模式（加风 2 档定时 8 分钟 + 照明开 结束波形）
void OneWire_SendWindUp2_LightOn_8min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0xBE, 0x97);
}
// 退出延时模式（加风 2 档定时 9 分钟 + 照明开 结束波形）
void OneWire_SendWindUp2_LightOn_9min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0xAE, 0x87);
}

// ----------------- 加风 3 档 + 照明开 + 定时 1~9 分钟 退出波形 -----------------
// 退出延时模式（加风 3 档定时 1 分钟 + 照明开 结束波形）
void OneWire_SendWindUp3_LightOn_1min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0xFE, 0xC7);
}
// 退出延时模式（加风 3 档定时 2 分钟 + 照明开 结束波形）
void OneWire_SendWindUp3_LightOn_2min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x0E, 0xD7);
}
// 退出延时模式（加风 3 档定时 3 分钟 + 照明开 结束波形）
void OneWire_SendWindUp3_LightOn_3min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x1E, 0xE7);
}
// 退出延时模式（加风 3 档定时 4 分钟 + 照明开 结束波形）
void OneWire_SendWindUp3_LightOn_4min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x2E, 0xF7);
}
// 退出延时模式（加风 3 档定时 5 分钟 + 照明开 结束波形）
void OneWire_SendWindUp3_LightOn_5min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x3E, 0x07);
}
// 退出延时模式（加风 3 档定时 6 分钟 + 照明开 结束波形）
void OneWire_SendWindUp3_LightOn_6min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x4E, 0x17);
}
// 退出延时模式（加风 3 档定时 7 分钟 + 照明开 结束波形）
void OneWire_SendWindUp3_LightOn_7min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x5E, 0x27);
}
// 退出延时模式（加风 3 档定时 8 分钟 + 照明开 结束波形）
void OneWire_SendWindUp3_LightOn_8min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x6E, 0x37);
}
// 退出延时模式（加风 3 档定时 9 分钟 + 照明开 结束波形）
void OneWire_SendWindUp3_LightOn_9min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x7E, 0x47);
}

// ----------------- 减风 1 档 + 照明开 + 定时 1~9 分钟 退出波形 -----------------
// 退出延时模式（减风 1 档定时 1 分钟 + 照明开 结束波形）
void OneWire_SendWindDown1_LightOn_1min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0xFE, 0xC7);
}
// 退出延时模式（减风 1 档定时 2 分钟 + 照明开 结束波形）
void OneWire_SendWindDown1_LightOn_2min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x0E, 0xD7);
}
// 退出延时模式（减风 1 档定时 3 分钟 + 照明开 结束波形）
void OneWire_SendWindDown1_LightOn_3min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x1E, 0xE7);
}
// 退出延时模式（减风 1 档定时 4 分钟 + 照明开 结束波形）
void OneWire_SendWindDown1_LightOn_4min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x2E, 0xF7);
}
// 退出延时模式（减风 1 档定时 5 分钟 + 照明开 结束波形）
void OneWire_SendWindDown1_LightOn_5min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x3E, 0x07);
}
// 退出延时模式（减风 1 档定时 6 分钟 + 照明开 结束波形）
void OneWire_SendWindDown1_LightOn_6min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x4E, 0x17);
}
// 退出延时模式（减风 1 档定时 7 分钟 + 照明开 结束波形）
void OneWire_SendWindDown1_LightOn_7min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x5E, 0x27);
}
// 退出延时模式（减风 1 档定时 8 分钟 + 照明开 结束波形）
void OneWire_SendWindDown1_LightOn_8min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x6E, 0x37);
}
// 退出延时模式（减风 1 档定时 9 分钟 + 照明开 结束波形）
void OneWire_SendWindDown1_LightOn_9min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x7E, 0x47);
}

// ----------------- 减风 2 档 + 照明开 + 定时 1~9 分钟 退出波形 -----------------
// 退出延时模式（减风 2 档定时 1 分钟 + 照明开 结束波形）
void OneWire_SendWindDown2_LightOn_1min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x0E, 0xD7);
}
// 退出延时模式（减风 2 档定时 2 分钟 + 照明开 结束波形）
void OneWire_SendWindDown2_LightOn_2min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x1E, 0xE7);
}
// 退出延时模式（减风 2 档定时 3 分钟 + 照明开 结束波形）
void OneWire_SendWindDown2_LightOn_3min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x2E, 0xF7);
}
// 退出延时模式（减风 2 档定时 4 分钟 + 照明开 结束波形）
void OneWire_SendWindDown2_LightOn_4min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x3E, 0x07);
}
// 退出延时模式（减风 2 档定时 5 分钟 + 照明开 结束波形）
void OneWire_SendWindDown2_LightOn_5min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x4E, 0x17);
}
// 退出延时模式（减风 2 档定时 6 分钟 + 照明开 结束波形）
void OneWire_SendWindDown2_LightOn_6min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x5E, 0x27);
}
// 退出延时模式（减风 2 档定时 7 分钟 + 照明开 结束波形）
void OneWire_SendWindDown2_LightOn_7min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x6E, 0x37);
}
// 退出延时模式（减风 2 档定时 8 分钟 + 照明开 结束波形）
void OneWire_SendWindDown2_LightOn_8min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x7E, 0x47);
}
// 退出延时模式（减风 2 档定时 9 分钟 + 照明开 结束波形）
void OneWire_SendWindDown2_LightOn_9min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x8E, 0x57);
}

// ----------------- 减风 3 档 + 照明开 + 定时 1~9 分钟 退出波形 -----------------
// 退出延时模式（减风 3 档定时 1 分钟 + 照明开 结束波形）
void OneWire_SendWindDown3_LightOn_1min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x1E, 0xE7);
}
// 退出延时模式（减风 3 档定时 2 分钟 + 照明开 结束波形）
void OneWire_SendWindDown3_LightOn_2min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x2E, 0xF7);
}
// 退出延时模式（减风 3 档定时 3 分钟 + 照明开 结束波形）
void OneWire_SendWindDown3_LightOn_3min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x3E, 0x07);
}
// 退出延时模式（减风 3 档定时 4 分钟 + 照明开 结束波形）
void OneWire_SendWindDown3_LightOn_4min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x4E, 0x17);
}
// 退出延时模式（减风 3 档定时 5 分钟 + 照明开 结束波形）
void OneWire_SendWindDown3_LightOn_5min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x5E, 0x27);
}
// 退出延时模式（减风 3 档定时 6 分钟 + 照明开 结束波形）
void OneWire_SendWindDown3_LightOn_6min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x6E, 0x37);
}
// 退出延时模式（减风 3 档定时 7 分钟 + 照明开 结束波形）
void OneWire_SendWindDown3_LightOn_7min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x7E, 0x47);
}
// 退出延时模式（减风 3 档定时 8 分钟 + 照明开 结束波形）
void OneWire_SendWindDown3_LightOn_8min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x8E, 0x57);
}
// 退出延时模式（减风 3 档定时 9 分钟 + 照明开 结束波形）
void OneWire_SendWindDown3_LightOn_9min_end(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x9E, 0x67);
}

/* ==============================================================================
 * 【第 12 部分】：延时调整 / 3秒倒计时波形（带照明）
 * ============================================================================== */
// ----------------- 减风 3 档 + 照明开 + 3秒延时调节波形 -----------------
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_9min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0xBE, 0x76); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_8min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0xAE, 0x66); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_7min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0x9E, 0x56); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_6min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0x8E, 0x46); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_5min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0x7E, 0x36); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_4min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0x6E, 0x26); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_3min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0x5E, 0x16); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_2min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0x4E, 0x06); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down3_1min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0x3E, 0xF6); }

// ----------------- 减风 2 档 + 照明开 + 3秒延时调节波形 -----------------
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_9min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0xAE, 0x65); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_8min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0x9E, 0x55); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_7min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0x8E, 0x45); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_6min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0x7E, 0x35); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_5min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0x6E, 0x25); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_4min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0x5E, 0x15); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_3min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0x4E, 0x05); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_2min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0x3E, 0xF5); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down2_1min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0x2E, 0xE5); }

// ----------------- 减风 1 档 + 照明开 + 3秒延时调节波形 -----------------
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_9min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0x9E, 0x54); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_8min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0x8E, 0x44); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_7min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0x7E, 0x34); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_6min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0x6E, 0x24); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_5min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0x5E, 0x14); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_4min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0x4E, 0x04); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_3min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0x3E, 0xF4); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_2min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0x2E, 0xE4); }
void OneWire_SendDelayAdjust_3sec_LightOn_Down1_1min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0x1E, 0xD4); }

// ----------------- 加风 1 档 + 照明开 + 3秒延时调节波形 -----------------
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_9min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0xBE, 0x74); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_8min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0xAE, 0x64); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_7min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0x9E, 0x54); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_6min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0x8E, 0x44); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_5min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0x7E, 0x34); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_4min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0x6E, 0x24); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_3min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0x5E, 0x14); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_2min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0x4E, 0x04); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up1_1min(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0x3E, 0xF4); }

// ----------------- 加风 2 档 + 照明开 + 3秒延时调节波形 -----------------
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_9min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0xAE, 0x65); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_8min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0x9E, 0x55); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_7min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0x8E, 0x45); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_6min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0x7E, 0x35); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_5min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0x6E, 0x25); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_4min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0x5E, 0x15); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_3min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0x4E, 0x05); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_2min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0x3E, 0xF5); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up2_1min(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0x2E, 0xE5); }

// ----------------- 加风 3 档 + 照明开 + 3秒延时调节波形 -----------------
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_9min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0x9E, 0x56); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_8min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0x8E, 0x46); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_7min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0x7E, 0x36); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_6min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0x6E, 0x26); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_5min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0x5E, 0x16); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_4min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0x4E, 0x06); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_3min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0x3E, 0xF6); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_2min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0x2E, 0xE6); }
void OneWire_SendDelayAdjust_3sec_LightOn_Up3_1min(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0x1E, 0xD6); }
// ----------------- 遥控开机+照明开 -----------------
void OneWire_SendPowerOnAndLightOn(void) { OneWire_SetCurrentFrame(0xFF, 0xEF, 0xDE, 0x97); }
// ----------------- 遥控开机+1档风机 -----------------
void OneWire_SendPowerOnAndWind1(void) { OneWire_SetCurrentFrame(0xFF, 0xFC, 0xDE, 0xA4); }
// ----------------- 遥控开机+1档风机+照明开 -----------------
void OneWire_SendPowerOnAndWind1_LightOn(void) { OneWire_SetCurrentFrame(0xFF, 0xEC, 0xCE, 0x84); }
// ----------------- 遥控开机+2档风机 -----------------
void OneWire_SendPowerOnAndWind2(void) { OneWire_SetCurrentFrame(0xFF, 0xFD, 0xDE, 0xA5); }
// ----------------- 遥控开机+2档风机+照明开 -----------------
void OneWire_SendPowerOnAndWind2_LightOn(void) { OneWire_SetCurrentFrame(0xFF, 0xED, 0xCE, 0x85); }
// ----------------- 遥控开机+3档风机 -----------------
void OneWire_SendPowerOnAndWind3(void) { OneWire_SetCurrentFrame(0xFF, 0xFE, 0xDE, 0xA6); }
// ----------------- 遥控开机+3档风机+照明开 -----------------
void OneWire_SendPowerOnAndWind3_LightOn(void) { OneWire_SetCurrentFrame(0xFF, 0xEE, 0xCE, 0x86); }
/* ==============================================================================
 * 【第 13 部分】：综合动态查表与调度接口
 * ============================================================================== */

// 根据当前风机档位 (0~3)、加/减风模式、照明状态 (0/1) 统一发送常规运行波形
void OneWire_SendNormalWaveform(uint8_t gear, uint8_t is_add_mode, uint8_t is_light_on)
{
    if (gear == 0)
    {
        if (is_light_on)
        {
            OneWire_SendLightOn();  // 纯照明开 (0xFF, 0xEF, 0xDE, 0x97)
        }
        else
        {
            OneWire_SendPowerOn();  // 待机开机/照明关 (0xFF, 0xFF, 0xEE, 0xB7)
        }
        return;
    }

    if (is_light_on)
    {
        // ------------- 风机运行 + 照明开 -------------
        if (is_add_mode)
        {
            if (gear == 3)      OneWire_SendWindUp3_LightOn();
            else if (gear == 2) OneWire_SendWindUp2_LightOn();
            else                OneWire_SendWindUp1_LightOn();
        }
        else
        {
            if (gear == 3)      OneWire_SendWindDown3_LightOn();
            else if (gear == 2) OneWire_SendWindDown2_LightOn();
            else                OneWire_SendWindDown1_LightOn();
        }
    }
    else
    {
        // ------------- 风机运行 + 照明关 -------------
        if (is_add_mode)
        {
            if (gear == 3)      OneWire_SendWindUp3();
            else if (gear == 2) OneWire_SendWindUp2();
            else                OneWire_SendWindUp1();
        }
        else
        {
            if (gear == 3)      OneWire_SendWindDown3();
            else if (gear == 2) OneWire_SendWindDown2();
            else                OneWire_SendWindDown1();
        }
    }
}

// 延时模式全状态调度（支持风机加/减档、1~9分钟、设置期/倒计时、以及带灯/无灯状态）
void OneWire_SendDelayModeByState(uint8_t gear, uint8_t minutes, uint8_t is_add_mode, uint8_t is_setting, uint8_t is_light_on)
{
    // =========================================================================
    // 【带照明开】：3 秒延时调节设置期表 (is_setting == 1, 1~9min: Byte2, Byte3)
    // =========================================================================
    // 加风 1 档 3 秒调整设置表 (Byte1 = 0xEC)
    static const uint8_t code delay_add_light_setting_g1[9][2] = {
        {0x3E, 0xF4}, {0x4E, 0x04}, {0x5E, 0x14},
        {0x6E, 0x24}, {0x7E, 0x34}, {0x8E, 0x44},
        {0x9E, 0x54}, {0xAE, 0x64}, {0xBE, 0x74}
    };
    // 加风 2 档 3 秒调整设置表 (Byte1 = 0xED)
    static const uint8_t code delay_add_light_setting_g2[9][2] = {
        {0x2E, 0xE5}, {0x3E, 0xF5}, {0x4E, 0x05},
        {0x5E, 0x15}, {0x6E, 0x25}, {0x7E, 0x35},
        {0x8E, 0x45}, {0x9E, 0x55}, {0xAE, 0x65}
    };
    // 加风 3 档 3 秒调整设置表 (Byte1 = 0xEE)
    static const uint8_t code delay_add_light_setting_g3[9][2] = {
        {0x1E, 0xD6}, {0x2E, 0xE6}, {0x3E, 0xF6},
        {0x4E, 0x06}, {0x5E, 0x16}, {0x6E, 0x26},
        {0x7E, 0x36}, {0x8E, 0x46}, {0x9E, 0x56}
    };

    // 减风 1 档 3 秒调整设置表 (Byte1 = 0xEC)
    static const uint8_t code delay_sub_light_setting_g1[9][2] = {
        {0x1E, 0xD4}, {0x2E, 0xE4}, {0x3E, 0xF4},
        {0x4E, 0x04}, {0x5E, 0x14}, {0x6E, 0x24},
        {0x7E, 0x34}, {0x8E, 0x44}, {0x9E, 0x54}
    };
    // 减风 2 档 3 秒调整设置表 (Byte1 = 0xED)
    static const uint8_t code delay_sub_light_setting_g2[9][2] = {
        {0x2E, 0xE5}, {0x3E, 0xF5}, {0x4E, 0x05},
        {0x5E, 0x15}, {0x6E, 0x25}, {0x7E, 0x35},
        {0x8E, 0x45}, {0x9E, 0x55}, {0xAE, 0x65}
    };
    // 减风 3 档 3 秒调整设置表 (Byte1 = 0xEE)
    static const uint8_t code delay_sub_light_setting_g3[9][2] = {
        {0x3E, 0xF6}, {0x4E, 0x06}, {0x5E, 0x16},
        {0x6E, 0x26}, {0x7E, 0x36}, {0x8E, 0x46},
        {0x9E, 0x56}, {0xAE, 0x66}, {0xBE, 0x76}
    };

    // =========================================================================
    // 【带照明开】：倒计时确认生效表 (is_setting == 0, 1~9min: Byte2, Byte3)
    // =========================================================================
    // 加风 1 档确认生效表 (Byte1 = 0xEC)
    static const uint8_t code delay_add_light_confirmed_g1[9][2] = {
        {0x2E, 0xE4}, {0x3E, 0xF4}, {0x4E, 0x04},
        {0x5E, 0x14}, {0x6E, 0x24}, {0x7E, 0x34},
        {0x8E, 0x44}, {0x9E, 0x54}, {0xAE, 0x64}
    };
    // 加风 2 档确认生效表 (Byte1 = 0xED)
    static const uint8_t code delay_add_light_confirmed_g2[9][2] = {
        {0x1E, 0xD5}, {0x2E, 0xE5}, {0x3E, 0xF5},
        {0x4E, 0x05}, {0x5E, 0x15}, {0x6E, 0x25},
        {0x7E, 0x35}, {0x8E, 0x45}, {0x9E, 0x55}
    };
    // 加风 3 档确认生效表 (Byte1 = 0xEE)
    static const uint8_t code delay_add_light_confirmed_g3[9][2] = {
        {0x0E, 0xC6}, {0x1E, 0xD6}, {0x2E, 0xE6},
        {0x3E, 0xF6}, {0x4E, 0x06}, {0x5E, 0x16},
        {0x6E, 0x26}, {0x7E, 0x36}, {0x8E, 0x46}
    };

    // 减风 1 档确认生效表 (Byte1 = 0xEC)
    static const uint8_t code delay_sub_light_confirmed_g1[9][2] = {
        {0x0E, 0xC4}, {0x1E, 0xD4}, {0x2E, 0xE4},
        {0x3E, 0xF4}, {0x4E, 0x04}, {0x5E, 0x14},
        {0x6E, 0x24}, {0x7E, 0x34}, {0x8E, 0x44}
    };
    // 减风 2 档确认生效表 (Byte1 = 0xED)
    static const uint8_t code delay_sub_light_confirmed_g2[9][2] = {
        {0x1E, 0xD5}, {0x2E, 0xE5}, {0x3E, 0xF5},
        {0x4E, 0x05}, {0x5E, 0x15}, {0x6E, 0x25},
        {0x7E, 0x35}, {0x8E, 0x45}, {0x9E, 0x55}
    };
    // 减风 3 档确认生效表 (Byte1 = 0xEE)
    static const uint8_t code delay_sub_light_confirmed_g3[9][2] = {
        {0x2E, 0xE6}, {0x3E, 0xF6}, {0x4E, 0x06},
        {0x5E, 0x16}, {0x6E, 0x26}, {0x7E, 0x36},
        {0x8E, 0x46}, {0x9E, 0x56}, {0xAE, 0x66}
    };

    if (minutes == 0)
    {
        OneWire_SendNormalWaveform(gear, is_add_mode, is_light_on);
        return;
    }
    if (minutes > 9) minutes = 9;

    if (!is_light_on)
    {
        // 无照明状态，调用原有关灯延时表 (自动按 is_setting 区分 3秒调节设置期 与 确认生效倒计时)
        OneWire_SendDelayModeByGear(gear, minutes, is_add_mode, is_setting);
        return;
    }

    // =========================================================================
    // 处于带照明状态时：
    // =========================================================================
    if (is_setting)
    {
        // ----------------- 3 秒延时调节设置期 -----------------
        if (is_add_mode)
        {
            if (gear == 3)
                OneWire_SetCurrentFrame(0xFF, 0xEE, delay_add_light_setting_g3[minutes - 1][0], delay_add_light_setting_g3[minutes - 1][1]);
            else if (gear == 2)
                OneWire_SetCurrentFrame(0xFF, 0xED, delay_add_light_setting_g2[minutes - 1][0], delay_add_light_setting_g2[minutes - 1][1]);
            else // gear == 1
                OneWire_SetCurrentFrame(0xFF, 0xEC, delay_add_light_setting_g1[minutes - 1][0], delay_add_light_setting_g1[minutes - 1][1]);
        }
        else
        {
            if (gear == 3)
                OneWire_SetCurrentFrame(0xFF, 0xEE, delay_sub_light_setting_g3[minutes - 1][0], delay_sub_light_setting_g3[minutes - 1][1]);
            else if (gear == 2)
                OneWire_SetCurrentFrame(0xFF, 0xED, delay_sub_light_setting_g2[minutes - 1][0], delay_sub_light_setting_g2[minutes - 1][1]);
            else // gear == 1
                OneWire_SetCurrentFrame(0xFF, 0xEC, delay_sub_light_setting_g1[minutes - 1][0], delay_sub_light_setting_g1[minutes - 1][1]);
        }
    }
    else
    {
        // ----------------- 确认生效后正式倒计时 -----------------
        if (is_add_mode)
        {
            if (gear == 3)
                OneWire_SetCurrentFrame(0xFF, 0xEE, delay_add_light_confirmed_g3[minutes - 1][0], delay_add_light_confirmed_g3[minutes - 1][1]);
            else if (gear == 2)
                OneWire_SetCurrentFrame(0xFF, 0xED, delay_add_light_confirmed_g2[minutes - 1][0], delay_add_light_confirmed_g2[minutes - 1][1]);
            else // gear == 1
                OneWire_SetCurrentFrame(0xFF, 0xEC, delay_add_light_confirmed_g1[minutes - 1][0], delay_add_light_confirmed_g1[minutes - 1][1]);
        }
        else
        {
            if (gear == 3)
                OneWire_SetCurrentFrame(0xFF, 0xEE, delay_sub_light_confirmed_g3[minutes - 1][0], delay_sub_light_confirmed_g3[minutes - 1][1]);
            else if (gear == 2)
                OneWire_SetCurrentFrame(0xFF, 0xED, delay_sub_light_confirmed_g2[minutes - 1][0], delay_sub_light_confirmed_g2[minutes - 1][1]);
            else // gear == 1
                OneWire_SetCurrentFrame(0xFF, 0xEC, delay_sub_light_confirmed_g1[minutes - 1][0], delay_sub_light_confirmed_g1[minutes - 1][1]);
        }
    }
}

// 延时模式倒计时结束退出波形全状态调度
void OneWire_SendDelayEndByState(uint8_t gear, uint8_t minutes, uint8_t is_add_mode, uint8_t is_light_on)
{
    // =========================================================================
    // 【无照明开】：延时结束退出表 (gear: 1~3, minutes: 1~9: Byte2, Byte3)
    // =========================================================================
    // 加风退出表 (无照明)
    static const uint8_t code delay_add_end_tab[3][9][2] = {
        // 1 档
        {
            {0x2E, 0xF7}, {0x3E, 0x07}, {0x4E, 0x17},
            {0x5E, 0x27}, {0x6E, 0x37}, {0x7E, 0x47},
            {0x8E, 0x57}, {0x9E, 0x67}, {0xAE, 0x77}
        },
        // 2 档
        {
            {0x1E, 0xE7}, {0x2E, 0xF7}, {0x3E, 0x07},
            {0x4E, 0x17}, {0x5E, 0x27}, {0x6E, 0x37},
            {0x7E, 0x47}, {0x8E, 0x57}, {0x9E, 0x67}
        },
        // 3 档
        {
            {0x0E, 0xD7}, {0x1E, 0xE7}, {0x2E, 0xF7},
            {0x3E, 0x07}, {0x4E, 0x17}, {0x5E, 0x27},
            {0x6E, 0x37}, {0x7E, 0x47}, {0x8E, 0x57}
        }
    };

    // 减风退出表 (无照明)
    static const uint8_t code delay_sub_end_tab[3][9][2] = {
        // 1 档
        {
            {0x0E, 0xD7}, {0x1E, 0xE7}, {0x2E, 0xF7},
            {0x3E, 0x07}, {0x4E, 0x17}, {0x5E, 0x27},
            {0x6E, 0x37}, {0x7E, 0x47}, {0x8E, 0x57}
        },
        // 2 档
        {
            {0x1E, 0xE7}, {0x2E, 0xF7}, {0x3E, 0x07},
            {0x4E, 0x17}, {0x5E, 0x27}, {0x6E, 0x37},
            {0x7E, 0x47}, {0x8E, 0x57}, {0x9E, 0x67}
        },
        // 3 档
        {
            {0x2E, 0xF7}, {0x3E, 0x07}, {0x4E, 0x17},
            {0x5E, 0x27}, {0x6E, 0x37}, {0x7E, 0x47},
            {0x8E, 0x57}, {0x9E, 0x67}, {0xAE, 0x77}
        }
    };

    // =========================================================================
    // 【带照明开】：延时结束退出表 (gear: 1~3, minutes: 1~9: Byte2, Byte3)
    // =========================================================================
    // 带照明开 + 加风延时结束退出表 (gear: 1~3, minutes: 1~9: Byte2, Byte3)
    static const uint8_t code delay_add_light_end_tab[3][9][2] = {
        // 1 档
        {
            {0x1E, 0xE7}, {0x2E, 0xF7}, {0x3E, 0x07},
            {0x4E, 0x17}, {0x5E, 0x27}, {0x6E, 0x37},
            {0x7E, 0x47}, {0x8E, 0x57}, {0x9E, 0x67}
        },
        // 2 档
        {
            {0x2E, 0xF7}, {0x1E, 0xE7}, {0x0E, 0xD7},
            {0xFE, 0xD7}, {0xEE, 0xC7}, {0xDE, 0xB7},
            {0xCE, 0xA7}, {0xBE, 0x97}, {0xAE, 0x87}
        },
        // 3 档
        {
            {0xFE, 0xC7}, {0x0E, 0xD7}, {0x1E, 0xE7},
            {0x2E, 0xF7}, {0x3E, 0x07}, {0x4E, 0x17},
            {0x5E, 0x27}, {0x6E, 0x37}, {0x7E, 0x47}
        }
    };

    // 带照明开 + 减风延时结束退出表 (gear: 1~3, minutes: 1~9: Byte2, Byte3)
    static const uint8_t code delay_sub_light_end_tab[3][9][2] = {
        // 1 档
        {
            {0xFE, 0xC7}, {0x0E, 0xD7}, {0x1E, 0xE7},
            {0x2E, 0xF7}, {0x3E, 0x07}, {0x4E, 0x17},
            {0x5E, 0x27}, {0x6E, 0x37}, {0x7E, 0x47}
        },
        // 2 档
        {
            {0x0E, 0xD7}, {0x1E, 0xE7}, {0x2E, 0xF7},
            {0x3E, 0x07}, {0x4E, 0x17}, {0x5E, 0x27},
            {0x6E, 0x37}, {0x7E, 0x47}, {0x8E, 0x57}
        },
        // 3 档
        {
            {0x1E, 0xE7}, {0x2E, 0xF7}, {0x3E, 0x07},
            {0x4E, 0x17}, {0x5E, 0x27}, {0x6E, 0x37},
            {0x7E, 0x47}, {0x8E, 0x57}, {0x9E, 0x67}
        }
    };

    if (gear < 1 || gear > 3 || minutes < 1 || minutes > 9)
    {
        if (is_light_on) OneWire_SendLightOn();
        else             OneWire_SendPowerOn();
        return;
    }

    if (!is_light_on)
    {
        if (is_add_mode)
        {
            OneWire_SetCurrentFrame(0xFF, 0xFF, delay_add_end_tab[gear - 1][minutes - 1][0], delay_add_end_tab[gear - 1][minutes - 1][1]);
        }
        else
        {
            OneWire_SetCurrentFrame(0xFF, 0xFF, delay_sub_end_tab[gear - 1][minutes - 1][0], delay_sub_end_tab[gear - 1][minutes - 1][1]);
        }
    }
    else
    {
        if (is_add_mode)
        {
            OneWire_SetCurrentFrame(0xFF, 0xFF, delay_add_light_end_tab[gear - 1][minutes - 1][0], delay_add_light_end_tab[gear - 1][minutes - 1][1]);
        }
        else
        {
            OneWire_SetCurrentFrame(0xFF, 0xFF, delay_sub_light_end_tab[gear - 1][minutes - 1][0], delay_sub_light_end_tab[gear - 1][minutes - 1][1]);
        }
    }
}

void OneWire_SendDelayModeByGear(uint8_t gear, uint8_t minutes, uint8_t is_add_mode, uint8_t is_setting)
{
    static const uint8_t code delay_add_tab_g1[9][2] = {
        {0x9E, 0x64}, {0x8E, 0x54}, {0x7E, 0x44},
        {0x6E, 0x34}, {0x5E, 0x24}, {0x4E, 0x14},
        {0x3E, 0x04}, {0x2E, 0xF4}, {0xBE, 0x84}
    };
    static const uint8_t code delay_add_tab_g2[9][2] = {
        {0xEE, 0xB5}, {0x7E, 0x45}, {0x6E, 0x35},
        {0x5E, 0x25}, {0x4E, 0x15}, {0x3E, 0x05},
        {0x2E, 0xF5}, {0x1E, 0xE5}, {0xAE, 0x75}
    };
    static const uint8_t code delay_add_tab_g3[9][2] = {
        {0x7E, 0x46}, {0x6E, 0x36}, {0x5E, 0x26},
        {0x4E, 0x16}, {0x3E, 0x06}, {0x2E, 0xF6},
        {0x1E, 0xE6}, {0x0E, 0xD6}, {0x9E, 0x66}
    };
    static const uint8_t code delay_sub_tab_g1_setting[9][2] = {
        {0x2E, 0xF4}, {0x3E, 0x04}, {0x4E, 0x14},
        {0x5E, 0x24}, {0x6E, 0x34}, {0x7E, 0x44},
        {0x8E, 0x54}, {0x9E, 0x64}, {0xAE, 0x74}
    };
    static const uint8_t code delay_sub_tab_g1[9][2] = {
        {0x1E, 0xE4}, {0x2E, 0xF4}, {0x3E, 0x04},
        {0x4E, 0x14}, {0x5E, 0x24}, {0x6E, 0x34},
        {0x7E, 0x44}, {0x8E, 0x54}, {0x9E, 0x64}
    };
    static const uint8_t code delay_sub_tab_g2_setting[9][2] = {
        {0x3E, 0x05}, {0x4E, 0x15}, {0x5E, 0x25},
        {0x6E, 0x35}, {0x7E, 0x45}, {0x8E, 0x55},
        {0x9E, 0x65}, {0xAE, 0x75}, {0xBE, 0x85}
    };
    static const uint8_t code delay_sub_tab_g2[9][2] = {
        {0x2E, 0xF5}, {0x3E, 0x05}, {0x4E, 0x15},
        {0x5E, 0x25}, {0x6E, 0x35}, {0x7E, 0x45},
        {0x8E, 0x55}, {0x9E, 0x65}, {0xAE, 0x75}
    };
    static const uint8_t code delay_sub_tab_g3_setting[9][2] = {
        {0x4E, 0x16}, {0x5E, 0x26}, {0x6E, 0x36},
        {0x7E, 0x46}, {0x8E, 0x56}, {0x9E, 0x66},
        {0xAE, 0x76}, {0xBE, 0x86}, {0xCE, 0x96}
    };
    static const uint8_t code delay_sub_tab_g3[9][2] = {
        {0x3E, 0x06}, {0x4E, 0x16}, {0x5E, 0x26},
        {0x6E, 0x36}, {0x7E, 0x46}, {0x8E, 0x56},
        {0x9E, 0x66}, {0xAE, 0x76}, {0xBE, 0x86}
    };

    if (minutes == 0)
    {
        if (is_add_mode)
        {
            if (gear == 3)      OneWire_SendWindUp3();
            else if (gear == 2) OneWire_SendWindUp2();
            else                OneWire_SendWindUp1();
        }
        else
        {
            if (gear == 3)      OneWire_SendWindDown3();
            else if (gear == 2) OneWire_SendWindDown2();
            else                OneWire_SendWindDown1();
        }
        return;
    }
    if (minutes > 9) minutes = 9;

    if (is_add_mode)
    {
        if (gear == 3)
            OneWire_SetCurrentFrame(0xFF, 0xFE, delay_add_tab_g3[minutes - 1][0], delay_add_tab_g3[minutes - 1][1]);
        else if (gear == 2)
            OneWire_SetCurrentFrame(0xFF, 0xFD, delay_add_tab_g2[minutes - 1][0], delay_add_tab_g2[minutes - 1][1]);
        else // gear == 1
            OneWire_SetCurrentFrame(0xFF, 0xFC, delay_add_tab_g1[minutes - 1][0], delay_add_tab_g1[minutes - 1][1]);
    }
    else
    {
        if (gear == 3)
        {
            if (is_setting)
            {
                OneWire_SetCurrentFrame(0xFF, 0xFE, delay_sub_tab_g3_setting[minutes - 1][0], delay_sub_tab_g3_setting[minutes - 1][1]);
            }
            else
            {
                OneWire_SetCurrentFrame(0xFF, 0xFE, delay_sub_tab_g3[minutes - 1][0], delay_sub_tab_g3[minutes - 1][1]);
            }
        }
        else if (gear == 2)
        {
            if (is_setting)
            {
                OneWire_SetCurrentFrame(0xFF, 0xFD, delay_sub_tab_g2_setting[minutes - 1][0], delay_sub_tab_g2_setting[minutes - 1][1]);
            }
            else
            {
                OneWire_SetCurrentFrame(0xFF, 0xFD, delay_sub_tab_g2[minutes - 1][0], delay_sub_tab_g2[minutes - 1][1]);
            }
        }
        else // gear == 1
        {
            if (is_setting)
            {
                OneWire_SetCurrentFrame(0xFF, 0xFC, delay_sub_tab_g1_setting[minutes - 1][0], delay_sub_tab_g1_setting[minutes - 1][1]);
            }
            else
            {
                OneWire_SetCurrentFrame(0xFF, 0xFC, delay_sub_tab_g1[minutes - 1][0], delay_sub_tab_g1[minutes - 1][1]);
            }
        }
    }
}

// 根据设定的风机档位 (1~3) 与设定延时分钟 (1~9)，发送对应的延时结束退出波形帧 (0xFF, 0xFF, Byte2, Byte3)
void OneWire_SendDelayMode_End(uint8_t gear, uint8_t minutes)
{
    // ================= 延时结束退出波形表 (gear: 1~3, minutes: 1~9: Byte2, Byte3) =================
    static const uint8_t code delay_end_tab[3][9][2] = {
        // 1 档 (gear=1) 1~9 分钟退出结束波形
        {
            {0x0E, 0xD7}, {0x1E, 0xE7}, {0x2E, 0xF7},
            {0x3E, 0x07}, {0x4E, 0x17}, {0x5E, 0x27},
            {0x6E, 0x37}, {0x7E, 0x47}, {0x8E, 0x57}
        },
        // 2 档 (gear=2) 1~9 分钟退出结束波形
        {
            {0x1E, 0xE7}, {0x2E, 0xF7}, {0x3E, 0x07},
            {0x4E, 0x17}, {0x5E, 0x27}, {0x6E, 0x37},
            {0x7E, 0x47}, {0x8E, 0x57}, {0x9E, 0x67}
        },
        // 3 档 (gear=3) 1~9 分钟退出结束波形
        {
            {0x2E, 0xF7}, {0x3E, 0x07}, {0x4E, 0x17},
            {0x5E, 0x27}, {0x6E, 0x37}, {0x7E, 0x47},
            {0x8E, 0x57}, {0x9E, 0x67}, {0xAE, 0x77}
        }
    };

    if (gear >= 1 && gear <= 3 && minutes >= 1 && minutes <= 9)
    {
        OneWire_SetCurrentFrame(0xFF, 0xFF, delay_end_tab[gear - 1][minutes - 1][0], delay_end_tab[gear - 1][minutes - 1][1]);
    }
    else
    {
        OneWire_SendPowerOn();
    }
}

// 【预留接口】定时 + 照明开 退出综合调度
void OneWire_SendDelayMode_LightOn_End(uint8_t gear, uint8_t minutes, uint8_t is_add_mode)
{
    OneWire_SendDelayEndByState(gear, minutes, is_add_mode, 1);
}

// 定时模式
void OneWire_SendTimerMode(void)
{
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0x7E, 0x77);
}

void OneWire_SendCommand(uint8_t cmd)
{
    OneWire_SendRawFrame(ONEWIRE_USER_CODE, cmd);
}

/* ==============================================================================
 * 【第 12 部分】：Timer2 后台硬件中断非阻塞发送引擎
 * ============================================================================== */
volatile uint8_t g_tx_frame[4] = {0xFF, 0xFF, 0xFE, 0xC7}; // 默认关机波形帧
volatile uint8_t g_frame_120ms_tick = 0;                    // 120ms 硬件单帧周期计数标志

// 定时器计数值常量定义 (基于 SC92R436 10MHz 系统时钟, TMCON/T2MOD 1T模式: 10 ticks/us, 1 tick = 0.1us)
#define TICKS_SYNC_HIGH         7520    // 752us 高电平 (752 * 10)
#define TICKS_SYNC_LOW_1        33770   // 6.754ms 长低电平分段1 (3377.0us)
#define TICKS_SYNC_LOW_2        33770   // 6.754ms 长低电平分段2 (3377.0us, 合计 67540 ticks = 6.754ms)
#define TICKS_WIDE_HIGH         15000   // 1.500ms 宽高电平 (1500 * 10)
#define TICKS_WIDE_LOW          7520    // 752us 宽低电平 (单bit 2252us)
#define TICKS_NARROW_HIGH       7520    // 752us 窄高电平 (752 * 10)
#define TICKS_NARROW_LOW        15000   // 1500us 窄低电平 (单bit 2252us)
#define TICKS_STOP_HIGH         7520    // 752us 结束脉冲 (752 * 10)
#define TICKS_GAP_CHUNK         19846   // 1984.6us (x20 = 39.692ms 帧间空闲低电平, 帧头周期严格 120.000ms)

#define RELOAD_TIMER2(cnt) do { \
    TL2 = (uint8_t)(65536 - (cnt)); \
    TH2 = (uint8_t)((65536 - (cnt)) >> 8); \
    RCAP2L = (uint8_t)(65536 - (cnt)); \
    RCAP2H = (uint8_t)((65536 - (cnt)) >> 8); \
} while(0)

typedef enum {
    TX_STATE_SYNC_HIGH = 0,
    TX_STATE_SYNC_LOW_1,
    TX_STATE_SYNC_LOW_2,
    TX_STATE_DATA_HIGH,
    TX_STATE_DATA_LOW,
    TX_STATE_STOP_HIGH,
    TX_STATE_GAP_LOW
} TxState_t;

static volatile TxState_t s_tx_state = TX_STATE_SYNC_HIGH;
static volatile uint8_t s_byte_idx = 0;
static volatile uint8_t s_bit_idx = 0;
static volatile uint8_t s_gap_cnt = 0;

void OneWire_SetCurrentFrame(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3)
{
    g_tx_frame[0] = b0;
    g_tx_frame[1] = b1;
    g_tx_frame[2] = b2;
    g_tx_frame[3] = b3;
}

void OneWire_Timer_Init(void)
{
    // 配置 Timer2 为 1T 模式 (SC92R436 的 Timer2 1T 控制位在 T2MOD.7)
    T2MOD |= 0x80;
    // 配置 Timer2 控制寄存器为 16 位自动重装载模式 (C/T2=0, CP/RL2=0)
    T2CON &= 0xFC;

    // 初始化引脚与状态
    SET_P51_LOW();
    s_tx_state = TX_STATE_SYNC_HIGH;
    s_byte_idx = 0;
    s_bit_idx = 0;
    s_gap_cnt = 0;

    // 预装载 752us 初始值并启动 Timer2 中断
    RELOAD_TIMER2(TICKS_SYNC_HIGH);
    TF2 = 0;
    ET2 = 1;  // 使能 Timer2 中断 (IE^5)
    TR2 = 1;  // 启动 Timer2
    EA = 1;   // 使能总中断
}

void OneWire_Timer_ISR(void)
{
    TF2 = 0; // 清除 Timer2 中断标志

    switch (s_tx_state)
    {
        case TX_STATE_SYNC_HIGH: // 1. 引导头高电平 (752us)
            SET_P51_HIGH();
            RELOAD_TIMER2(TICKS_SYNC_HIGH);
            s_tx_state = TX_STATE_SYNC_LOW_1;
            break;

        case TX_STATE_SYNC_LOW_1: // 2. 引导头长低电平分段1 (3377.0us)
            SET_P51_LOW();
            RELOAD_TIMER2(TICKS_SYNC_LOW_1);
            s_tx_state = TX_STATE_SYNC_LOW_2;
            break;

        case TX_STATE_SYNC_LOW_2: // 3. 引导头长低电平分段2 (3377.0us, 合计 6.754ms)
            RELOAD_TIMER2(TICKS_SYNC_LOW_2);
            s_byte_idx = 0;
            s_bit_idx = 0;
            s_tx_state = TX_STATE_DATA_HIGH;
            break;

        case TX_STATE_DATA_HIGH: // 4. 数据位高电平 (宽: 1.500ms, 窄: 752us)
            SET_P51_HIGH();
            if ((g_tx_frame[s_byte_idx] >> s_bit_idx) & 0x01)
            {
                RELOAD_TIMER2(TICKS_WIDE_HIGH);
            }
            else
            {
                RELOAD_TIMER2(TICKS_NARROW_HIGH);
            }
            s_tx_state = TX_STATE_DATA_LOW;
            break;

        case TX_STATE_DATA_LOW: // 5. 数据位低电平 (宽: 752us, 窄: 1500us)
            SET_P51_LOW();
            if ((g_tx_frame[s_byte_idx] >> s_bit_idx) & 0x01)
            {
                RELOAD_TIMER2(TICKS_WIDE_LOW);
            }
            else
            {
                RELOAD_TIMER2(TICKS_NARROW_LOW);
            }
            // 步进到下一个 bit / byte
            s_bit_idx++;
            if (s_bit_idx >= 8)
            {
                s_bit_idx = 0;
                s_byte_idx++;
            }
            if (s_byte_idx >= 4)
            {
                s_tx_state = TX_STATE_STOP_HIGH; // 32 位发送完成，进结束位
            }
            else
            {
                s_tx_state = TX_STATE_DATA_HIGH;
            }
            break;

        case TX_STATE_STOP_HIGH: // 6. 结束脉冲 (752us)
            SET_P51_HIGH();
            RELOAD_TIMER2(TICKS_STOP_HIGH);
            s_gap_cnt = 0;
            s_tx_state = TX_STATE_GAP_LOW;
            break;

        case TX_STATE_GAP_LOW: // 7. 帧间空闲低电平 (39.692ms, 分20次1984.6us微延时，帧头周期严格120.000ms)
            SET_P51_LOW();
            RELOAD_TIMER2(TICKS_GAP_CHUNK);
            s_gap_cnt++;
            if (s_gap_cnt >= 20)
            {
                g_frame_120ms_tick++;             // 标记一轮完整 120ms 单线帧发送完毕
                s_tx_state = TX_STATE_SYNC_HIGH; // 自动开启下一轮发送
            }
            break;

        default:
            s_tx_state = TX_STATE_SYNC_HIGH;
            break;
    }
}
