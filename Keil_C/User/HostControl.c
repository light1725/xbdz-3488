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
 * 2. 动态序列号与核心数学生成引擎
 * ============================================================================== */
// 上电默认滚动计数器 H2 = 0x0F (上电初始关机帧为 0xFF, 0xFF, 0xFE, 0xC7)
static uint8_t s_rolling_h2 = 0x0F;

/**
  * @brief  统一单线波形动态生成引擎 (基于原厂 16 模滚动序列号与线性校验和数学模型)
  * @param  gear: 当前风机档位 (0: 停机/待机, 1: 1档, 2: 2档, 3: 3档)
  * @param  is_light_on: 照明状态 (0: 关, 1: 开)
  * @param  is_new_action: 是否为新的按键动作 (1: 触发 H2 自减 1, 0: 维持当前 H2 仅刷新物理状态)
  */
void OneWire_UpdateState(uint8_t gear, uint8_t is_light_on, uint8_t is_new_action)
{
    uint8_t h1, l1, b1;
    uint8_t h2, l2, b2;
    uint8_t h3, l3, b3;

    // 1. 若为新的按键动作，序列号 H2 自减 1 (16模循环: 0xF -> 0xE -> 0xD -> ... -> 0x0 -> 0xF)
    if (is_new_action)
    {
        s_rolling_h2 = (s_rolling_h2 == 0) ? 0x0F : (s_rolling_h2 - 1);
    }

    // 2. 构造 B1 (设备物理状态: H1=照明, L1=档位)
    h1 = is_light_on ? 0x0E : 0x0F;
    l1 = (gear == 0) ? 0x0F : (0x0B + gear);
    b1 = (h1 << 4) | l1;

    // 3. 构造 B2 (动态动作控制字: H2=滚动序号, L2=0xE)
    h2 = s_rolling_h2;
    l2 = 0x0E;
    b2 = (h2 << 4) | l2;

    // 4. 严格按照原厂公式计算校验和 B3
    h3 = (h1 + h2 - 18) & 0x0F;
    l3 = (l1 + l2 - 22) & 0x0F;
    b3 = (h3 << 4) | l3;

    // 5. 原子装载到发送缓冲区
    OneWire_SetCurrentFrame(0xFF, b1, b2, b3);
}

/* ==============================================================================
 * 3. 业务包装接口 (兼容现有主逻辑调用)
 * ============================================================================== */
void OneWire_SendPowerOn(void)
{
    OneWire_UpdateState(0, 0, 1);
}

void OneWire_SendPowerOff(void)
{
    OneWire_UpdateState(0, 0, 1);
}

void OneWire_SendLightOn(void)
{
    OneWire_UpdateState(0, 1, 1);
}

void OneWire_SendLightOff(void)
{
    OneWire_UpdateState(0, 0, 1);
}

void OneWire_SendNormalWaveform(uint8_t gear, uint8_t is_add_mode, uint8_t is_light_on)
{
    if (is_add_mode) {}
    OneWire_UpdateState(gear, is_light_on, 1);
}

void OneWire_SendDelayModeByState(uint8_t gear, uint8_t minutes, uint8_t is_add_mode, uint8_t is_setting, uint8_t is_light_on)
{
    if (minutes || is_add_mode || is_setting) {}
    // 无论是进入延时、调时间按键、还是 3 秒超时确认生效，均触发一次 H2 自减 1，通知主控板蜂鸣响应
    OneWire_UpdateState(gear, is_light_on, 1);
}

void OneWire_SendDelayEndByState(uint8_t gear, uint8_t minutes, uint8_t is_add_mode, uint8_t is_light_on)
{
    if (gear || minutes || is_add_mode || is_light_on) {}
    // 延时倒计时结束：自动关闭风机且强制关闭照明(gear=0, is_light_on=0)，触发待机状态更新
    OneWire_UpdateState(0, 0, 1);
}

void OneWire_SendPowerOnAndLightOn(void)
{
    OneWire_UpdateState(0, 1, 1);
}

void OneWire_SendPowerOnAndWind1(void)
{
    OneWire_UpdateState(1, 0, 1);
}

void OneWire_SendPowerOnAndWind1_LightOn(void)
{
    OneWire_UpdateState(1, 1, 1);
}

void OneWire_SendPowerOnAndWind2(void)
{
    OneWire_UpdateState(2, 0, 1);
}

void OneWire_SendPowerOnAndWind2_LightOn(void)
{
    OneWire_UpdateState(2, 1, 1);
}

void OneWire_SendPowerOnAndWind3(void)
{
    OneWire_UpdateState(3, 0, 1);
}

void OneWire_SendPowerOnAndWind3_LightOn(void)
{
    OneWire_UpdateState(3, 1, 1);
}

/* ==============================================================================
 * 4. Timer2 后台硬件中断非阻塞发送引擎
 * ============================================================================== */
volatile uint8_t g_tx_frame[4] = {0xFF, 0xFF, 0xFE, 0xC7}; // 默认上电关机波形帧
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
    ET2 = 0; // 临界区保护：关 Timer2 中断，防止中途被打断导致数据撕裂

    g_tx_frame[0] = b0;
    g_tx_frame[1] = b1;
    g_tx_frame[2] = b2;
    g_tx_frame[3] = b3;

    ET2 = 1; // 恢复 Timer2 中断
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
    s_rolling_h2 = 0x0F; // 上电初始化滚动序列号为 0xF

    // 预装载 752us 初始值并启动 Timer2 中断
    RELOAD_TIMER2(TICKS_SYNC_HIGH);
    TF2 = 0;
    IP |= 0x20; // 设置 Timer2 为高优先级中断，保证单线通讯发送时序稳定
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
