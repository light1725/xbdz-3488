/*****************************************************************************************************
  * @copyright	(c)  Shenzhen Saiyuan Microelectronics Co., Ltd
  * @file	main.c
  * @author	
  * @version 	V3.2.0
  * @date	2022.02.16
  * @brief	Main Function
  * @details Contains the MCU initialization function and its H file
  ***************************************************************************************************/ 


#include "SC_Init.h"	// MCU initialization header file, including all firmware library header files
#include "SC_it.h"
#include "..\Drivers\SCDriver_list.h"
#include "HeadFiles\SysFunVarDefine.h"
#include "BSP.h"
#include "LED.h"
#include "TouchKey.h"
#include "HostControl.h"


/* 触控按键全局键值 */
unsigned long int exKeyValueFlag = 0;

/* 状态锁定与释放消抖变量 (杜绝脱机运行时手指长按或电气纹波导致的高频连击/乱闪) */
unsigned long int key_locked = 0;       // 当前处于触发锁定中的键值
unsigned char release_cnt = 0;          // 松开确认计数器

#define RELEASE_DEBOUNCE_CNT  18        // 连续 18 轮扫描为 0 才确认用户彻底松手
#define DELAY_1MIN_FRAMES     493       // 延时每分钟帧数(实测硬件帧周期121.67ms校准: 493帧 x 121.67ms = 59.98秒/分钟，彻底消除9分钟累计超出7~8秒误差)
#define AUTO_OFF_2MIN_FRAMES  986       // 2分钟无操作自动关机帧数(493 x 2 = 986帧 = 120.0秒)

/* 5 颗 LED 独立亮度级别 (0: 灭, 1: 50% 亮度, 2: 100% 亮度) —— 初始上电默认 LED5 50% 亮度常亮，LED1~4 灭 */
unsigned char led1_level = 0;
unsigned char led2_level = 0;
unsigned char led3_level = 0;
unsigned char led4_level = 0;
unsigned char led5_level = 0; // 初始上电/复位默认全灭 (自检完成后进入微光待机)

/* 风机当前挡位状态 (0: 0档/停机, 1: 1档, 2: 2档, 3: 3档) —— KEY2(加风)与KEY3(减风)双向实时关联 */
unsigned char wind_gear = 0;
unsigned char wind_mode = 1;            // 1: 加挡模式 (KEY2), 0: 减挡模式 (KEY3) —— 延时时自动调用对应加/减挡延时波形

/* 延时模式控制变量 */
unsigned char delay_mode_active = 0;    // 0: 未处于延时模式, 1: 处于延时模式
unsigned char delay_setting_active = 0; // 1: 处于 3 秒设置调节窗口期内, 0: 设置完成进入倒计时
unsigned char delay_minutes = 9;        // 当前延时分钟数 (0~9)
unsigned char delay_confirmed_minutes = 9; // 3秒调节结束后确定生效的延时分钟数 (1~9)
unsigned char delay_confirmed_gear = 1;    // 3秒调节结束后确定生效的风机档位 (1~3)
unsigned char delay_confirm_anim_phase = 0; // 延时确认后闪烁动画: 0=常亮倒计时, 1=闪烁档位, 2=闪烁延时时间
unsigned int  delay_confirm_anim_cnt = 0;   // 确认闪烁动画帧计数器
unsigned int  delay_3s_frame_cnt = 0;   // 3 秒调节超时计数器 (25 帧 x 120ms = 3.0 秒)
unsigned int  delay_1min_frame_cnt = 0; // 1 分钟倒计时计数器 (500 帧 x 120ms = 60.0 秒)

/* 开机待机无操作 2 分钟自动关机控制变量 */
unsigned int  auto_off_frame_cnt = 0;   // 2 分钟超时计数器 (1000 帧 x 120ms = 120.0 秒)

/**
  * @brief  延时倒计时期间切换风机档位处理函数
  * @note   立即显示当前切换后的风机档位，持续约 1.2 秒后自动恢复显示剩余延时时间
  */
static void Delay_Switch_Gear_Process(void)
{
    delay_confirmed_gear = wind_gear;
    delay_confirm_anim_phase = 3; // 阶段 3：延时期间切换档位，先显示当前档位，再恢复显示延时时间
    delay_confirm_anim_cnt = 0;
    seg_num = wind_gear;          // 立即显示当前风机档位 (1~3)
    seg_flash_en = 0;             // 常亮显示当前档位
    LED_Reset_Flash();
    OneWire_SendDelayModeByState(wind_gear, delay_confirmed_minutes, wind_mode, 0, (led4_level == 2));
}

/**
  * @brief  KEY5 按键触发自定义业务逻辑接口
  * @note   按下 KEY5：控制 LED1~4 以 50% 亮度点亮，LED5 升至 100% 满亮度，发送【开机波形--新】
  *         再次按下 KEY5：控制 LED1~4 全部熄灭，LED5 再次回到 50% 亮度，发送【关机波形--新】
  * @param  None
  * @retval None
  */
void KEY5_User_Process(void)
{
    // 重置延时与自动关机状态
    delay_mode_active = 0;
    delay_setting_active = 0;
    delay_confirm_anim_phase = 0;
    delay_confirm_anim_cnt = 0;
    delay_minutes = 9;
    delay_confirmed_minutes = 9;
    delay_confirmed_gear = 1;
    delay_3s_frame_cnt = 0;
    delay_1min_frame_cnt = 0;
    auto_off_frame_cnt = 0;

    // =========================================================================
    // 按下 KEY5：LED1~4 以 50% 亮度点亮，LED5 为 100% 满亮度，数码管显示 0，发送【开机波形--新】
    // 再次按下 KEY5：LED1~4 全部熄灭，LED5 再次回到 50% 亮度，数码管熄灭，发送【关机波形--新】
    // =========================================================================
    if (led5_level == 2)
    {
        // 处于开机状态时按 KEY5：执行关机
        led1_level = 0;
        led2_level = 0;
        led3_level = 0;
        led4_level = 0;
        led5_level = 1; // LED5 回到待机微光 (由 Timer0 扫描按 10% 占空比驱动)
        wind_gear = 0;  // 关机时重置风机挡位状态
        wind_mode = 1;  // 关机时重置风机模式为加风模式
        seg_on = 0;     // 关机时关闭数码管
        seg_num = 0;
        seg_flash_en = 0; // 停止闪烁
        
        delay_mode_active = 0;
        delay_setting_active = 0;
        delay_confirm_anim_phase = 0;
        delay_confirm_anim_cnt = 0;
        
        IO14 = 1;       // COM1 截止
        IO17 = 1;       // COM2 截止
        IO15 = 1;       // P1.5 输出高电平截止数码管
        IO16 = 1;       // P1.6 先置高截止，交由 Timer0 10% PWM 扫描驱动，避免 100% 强亮闪一下
        P2 = 0x00;      // P2 拉低消影
        
        // 切换发送【关机波形--新】(0xFF, 0xFF, 0xFE, 0xC7)
        OneWire_SendPowerOff();
    }
    else
    {
        // 处于关机待机状态 (led5_level != 2) 时按 KEY5：执行开机
        led1_level = 1;
        led2_level = 1;
        led3_level = 1;
        led4_level = 1;
        led5_level = 2; // 4 灯点亮时 LED5 为 100% 满亮度
        wind_gear = 0;  // 开机时初始默认 0 挡位
        seg_on = 1;     // 开机点亮数码管 (P1.5拉低，显示0)
        seg_num = 0;    // 显示数字 0
        seg_flash_en = 0; // 停止闪烁
        
        delay_mode_active = 0;
        delay_setting_active = 0;
        delay_confirm_anim_phase = 0;
        delay_confirm_anim_cnt = 0;
        
        // 切换发送【开机波形--新】(0xFF, 0xFF, 0xEE, 0xB7)
        OneWire_SendPowerOn();
    }
}

/**
  * @brief  按键响应与业务逻辑处理函数
  * @note   KEY5 开机状态下：
  *         - KEY1: 风机运行中按 KEY1 进延时模式 (初始 9 分钟，3 秒内按 KEY2/KEY3 调 0~9 分钟)
  *         - KEY2: 风机加风 (1->2->3->0 循环) / 延时 3 秒设置期内加时间
  *         - KEY3: 风机减风 (3->2->1->0 循环) / 延时 3 秒设置期内减时间
  *         - KEY4: 切换发送【照明开--新】/【开机波形--新】
  *         - KEY5: 一键开机/关机
  * @param  None
  * @retval None
  */
void KEYCode(void)
{
    if (exKeyValueFlag != 0)
    {
        release_cnt = 0; // 手指按住中，重置释放消抖计数
        
        // 仅在无按键锁定（即新的一次按下动作）时触发翻转
        if (key_locked == 0)
        {
            // =========================================================================
            // 【关机状态绝对保护】：在关机状态下 (led5_level != 2)，除 KEY5(电源键) 开机外，
            // 绝对不能触发其他任何功能 (KEY1 延时、KEY2 加风、KEY3 减风、KEY4 照明全部屏蔽)
            // =========================================================================
            if (led5_level != 2)
            {
                if (exKeyValueFlag & (1UL << 6)) // 仅响应 KEY5 (TK6) 电源开机键
                {
                    key_locked = (1UL << 6);
                    KEY5_User_Process();
                }
                else
                {
                    key_locked = exKeyValueFlag; // 锁定其他误触按键，防止重复响应，直至彻底松手
                }
                return; // 关机状态下直接退出，杜绝触发任何其他功能
            }

            auto_off_frame_cnt = 0; // 开机状态下只要有任何按键按下，清零 2 分钟无操作自动关机计时器
            
            // 按键 1 (TK4: 1UL<<4): 在开机且风机启动状态下，按 KEY1 进入延时模式 (初始 9 分钟，3秒调节窗口)
            if (exKeyValueFlag & (1UL << 4))
            {
                key_locked = (1UL << 4);
                if (led5_level == 2 && wind_gear > 0) // 开机且风机运行中
                {
                    if (delay_mode_active == 0)
                    {
                        // 首次进入延时模式：初始 9 分钟，开启 3 秒设置调节窗口，数码管显示 9 且 500ms 闪烁
                        delay_mode_active = 1;
                        delay_setting_active = 1;
                        delay_confirm_anim_phase = 0;
                        delay_confirm_anim_cnt = 0;
                        delay_minutes = 9;
                        delay_3s_frame_cnt = 0;
                        delay_1min_frame_cnt = 0;
                        led1_level = 2; // LED1 满亮指示延时模式激活
                        seg_on = 1;
                        seg_num = 9;      // 显示数字 9 (0x5F)
                        seg_flash_en = 1; // 开启 500ms 闪烁
                        LED_Reset_Flash();
                        OneWire_SendDelayModeByState(wind_gear, delay_minutes, wind_mode, 1, (led4_level == 2)); // 发送进入延时模式波形
                    }
                    else
                    {
                        // 延时运行中再次按下 KEY1：退出延时模式，恢复正常风机常开
                        delay_mode_active = 0;
                        delay_setting_active = 0;
                        delay_confirm_anim_phase = 0;
                        delay_confirm_anim_cnt = 0;
                        seg_flash_en = 0;    // 停止闪烁
                        seg_num = wind_gear; // 恢复显示风机档位
                        led1_level = 1;
                        OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));
                    }
                }
            }
            // 按键 2 (TK5: 1UL<<5): 加风逻辑 / 延时设置 3 秒内【加延时时间】
            else if (exKeyValueFlag & (1UL << 5))
            {
                key_locked = (1UL << 5);
                if (led5_level == 2) // 仅在 KEY5 开机状态下执行
                {
                    if (delay_mode_active && delay_setting_active)
                    {
                        // 3 秒调节窗口内：KEY2 为增加延时时间 (0~9分钟循环，9 再次按回到 0)
                        delay_3s_frame_cnt = 0; // 重置 3 秒倒计时
                        if (delay_minutes < 9)
                        {
                            delay_minutes++;
                        }
                        else
                        {
                            delay_minutes = 0; // 9 -> 0 循环
                        }
                        seg_num = delay_minutes; // 数码管显示调节后的延时时间 (0~9)
                        seg_flash_en = 1;        // 保持 500ms 闪烁
                        LED_Reset_Flash();
                        OneWire_SendDelayModeByState(wind_gear, delay_minutes, wind_mode, 1, (led4_level == 2));
                    }
                    else
                    {
                        // 正常加风或延时倒计时中调整风速 (不退出延时模式，不影响倒计时时间，先显示当前档位再显示延时时间)
                        wind_mode = 1; // 记录当前为加挡模式

                        if (wind_gear == 0)
                        {
                            wind_gear = 1;
                            led2_level = 2;          // KEY2 满亮度指示
                            led3_level = 1;
                            if (delay_mode_active)
                            {
                                Delay_Switch_Gear_Process();
                            }
                            else
                            {
                                seg_num = 1;             // 触发风机加档1档：数码管显示数字 1
                                OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));   // 第 1 次: 升至 1 档
                            }
                        }
                        else if (wind_gear == 1)
                        {
                            wind_gear = 2;
                            led2_level = 2;
                            led3_level = 1;
                            if (delay_mode_active)
                            {
                                Delay_Switch_Gear_Process();
                            }
                            else
                            {
                                seg_num = 2;             // 触发风机加档2档：数码管显示数字 2
                                OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));   // 第 2 次: 升至 2 档
                            }
                        }
                        else if (wind_gear == 2)
                        {
                            wind_gear = 3;
                            led2_level = 2;
                            led3_level = 1;
                            if (delay_mode_active)
                            {
                                Delay_Switch_Gear_Process();
                            }
                            else
                            {
                                seg_num = 3;             // 数码管显示数字 3
                                OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));   // 第 3 次: 升至 3 档
                            }
                        }
                        else // wind_gear == 3
                        {
                            wind_gear = 0;
                            seg_num = 0;             // 数码管显示数字 0
                            led2_level = 1;          // 恢复 50% 基础亮度
                            led3_level = 1;
                            if (delay_mode_active)
                            {
                                // 风机停转归零档位时退出延时模式
                                delay_mode_active = 0;
                                delay_setting_active = 0;
                                delay_confirm_anim_phase = 0;
                                delay_confirm_anim_cnt = 0;
                                seg_flash_en = 0;
                                led1_level = 1;
                            }
                            OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));  // 取消加风回到 0 档
                        }
                    }
                }
            }
            // 按键 3 (TK7: 1UL<<7): 减风逻辑 / 延时设置 3 秒内【减延时时间】
            else if (exKeyValueFlag & (1UL << 7))
            {
                key_locked = (1UL << 7);
                if (led5_level == 2) // 仅在 KEY5 开机状态下执行
                {
                    if (delay_mode_active && delay_setting_active)
                    {
                        // 3 秒调节窗口内：KEY3 为减少延时时间 (0~9分钟循环，0 减至 0 再次按下回到 9 分钟显示，并不退出延时模式)
                        delay_3s_frame_cnt = 0; // 重置 3 秒倒计时
                        if (delay_minutes > 0)
                        {
                            delay_minutes--;
                        }
                        else
                        {
                            delay_minutes = 9; // 0 分钟时再次按下回到 9 分钟 (0->9 循环)
                        }
                        seg_num = delay_minutes; // 数码管显示调节后的延时时间 (0~9)
                        seg_flash_en = 1;        // 保持 500ms 闪烁
                        LED_Reset_Flash();
                        OneWire_SendDelayModeByState(wind_gear, delay_minutes, wind_mode, 1, (led4_level == 2));
                    }
                    else
                    {
                        // 正常减风或延时倒计时中调整风速 (不退出延时模式，不影响倒计时时间，先显示当前档位再显示延时时间)
                        wind_mode = 0; // 记录当前为减挡模式

                        if (wind_gear == 0 || wind_gear == 3)
                        {
                            if (wind_gear == 0)
                            {
                                wind_gear = 3;
                                led3_level = 2;          // KEY3 满亮度指示
                                led2_level = 1;
                                if (delay_mode_active)
                                {
                                    Delay_Switch_Gear_Process();
                                }
                                else
                                {
                                    seg_num = 3;             // 触发风机减档3档：数码管显示数字 3
                                    OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2)); // 从 0 档按减风直接进入 3 档
                                }
                            }
                            else // wind_gear == 3
                            {
                                wind_gear = 2;
                                led3_level = 2;
                                led2_level = 1;
                                if (delay_mode_active)
                                {
                                    Delay_Switch_Gear_Process();
                                }
                                else
                                {
                                    seg_num = 2;             // 触发风机减档2档：数码管显示数字 2
                                    OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2)); // 3档 -> 2档: 发送减风 2 档
                                }
                            }
                        }
                        else if (wind_gear == 2)
                        {
                            wind_gear = 1;
                            led3_level = 2;
                            led2_level = 1;
                            if (delay_mode_active)
                            {
                                Delay_Switch_Gear_Process();
                            }
                            else
                            {
                                seg_num = 1;                 // 触发风机减档1档：数码管显示数字 1
                                OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));     // 2档 -> 1档: 发送减风 1 档
                            }
                        }
                        else // wind_gear == 1
                        {
                            wind_gear = 0;
                            seg_num = 0;                // 取消减风回到 0 档：数码管显示数字 0
                            led3_level = 1;              // 恢复 50% 基础亮度
                            led2_level = 1;
                            if (delay_mode_active)
                            {
                                // 风机停转归零档位时退出延时模式
                                delay_mode_active = 0;
                                delay_setting_active = 0;
                                delay_confirm_anim_phase = 0;
                                delay_confirm_anim_cnt = 0;
                                seg_flash_en = 0;
                                led1_level = 1;
                            }
                            OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));   // 取消减风回到 0 档
                        }
                    }
                }
            }
            // 按键 4 (TK3: 1UL<<3): 在按下 KEY5 的前提下，切换照明开关并联动当前风机档位与延时状态
            else if (exKeyValueFlag & (1UL << 3))
            {
                key_locked = (1UL << 3);
                if (led4_level == 1)
                {
                    led4_level = 2; // 50% -> 100% (开灯)
                }
                else if (led4_level == 2)
                {
                    led4_level = 1; // 100% -> 50% (关灯)
                }
                else
                {
                    led4_level = 2; // 0% -> 100% (开灯)
                }
                
                // 联动发送当前最新照明与风机/延时状态组合波形
                if (delay_mode_active)
                {
                    if (delay_setting_active)
                    {
                        OneWire_SendDelayModeByState(wind_gear, delay_minutes, wind_mode, 1, (led4_level == 2));
                    }
                    else
                    {
                        OneWire_SendDelayModeByState(wind_gear, delay_confirmed_minutes, wind_mode, 0, (led4_level == 2));
                    }
                }
                else
                {
                    OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));
                }
            }
            // 按键 5 (TK6: 1UL<<6): 触发 4 灯 50% 一键全亮/全关接口
            else if (exKeyValueFlag & (1UL << 6))
            {
                key_locked = (1UL << 6);
                KEY5_User_Process(); // 触发用户接口
            }
        }
    }
    else
    {
        // 当扫描结果为 0 时，进行连续释放确认消抖
        if (key_locked != 0)
        {
            release_cnt++;
            if (release_cnt >= RELEASE_DEBOUNCE_CNT)
            {
                key_locked = 0; // 确认彻底松手，解锁状态机，准备响应下一次按下
                release_cnt = 0;
            }
        }
    }
}

/**
  * @brief  延时模式 3 秒调节窗口与定时倒计时处理
  * @note   基于硬件 Timer2 120ms 单线帧周期触发 (25 帧 = 3 秒, 500 帧 = 1 分钟)
  */
void Delay_Mode_Tick_Process(void)
{
    if (g_frame_120ms_tick > 0)
    {
        g_frame_120ms_tick = 0;
        
        if (delay_mode_active)
        {
            if (delay_setting_active)
            {
                // 3 秒设置调节窗口期 (25 帧 x 120ms = 3.0 秒)
                delay_3s_frame_cnt++;
                if (delay_3s_frame_cnt >= 25)
                {
                    if (delay_minutes == 0)
                    {
                        // 若 3 秒设置期结束时停留在 0 分钟：取消延时模式，恢复正常风机常开
                        delay_mode_active = 0;
                        delay_setting_active = 0;
                        seg_flash_en = 0;
                        seg_num = wind_gear;
                        led1_level = 1;
                        OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));
                    }
                    else
                    {
                        delay_setting_active = 0; // 3 秒无按键操作，设置确认完成，进入正式延时倒计时
                        delay_1min_frame_cnt = 0;
                        delay_confirmed_minutes = delay_minutes; // 记录确定生效的延时分钟数 (1~9)
                        delay_confirmed_gear = wind_gear;       // 记录确定生效的风机档位 (1~3)
                        OneWire_SendDelayModeByState(wind_gear, delay_minutes, wind_mode, 0, (led4_level == 2)); // 3秒超时确认生效，发送确定波形
                        
                        // 确认进入延时模式：停止闪烁，先常亮显示当前风机档位约 1 秒，再切换回常亮显示延时时间
                        delay_confirm_anim_phase = 1;
                        delay_confirm_anim_cnt = 0;
                        seg_num = wind_gear;
                        seg_flash_en = 0;
                        LED_Reset_Flash();
                    }
                }
            }
            else
            {
                // 确认进入延时模式或延时期间切换风机档位：不闪烁，先常亮显示当前风机档位约 1 秒，再切换回常亮显示延时时间
                if (delay_confirm_anim_phase != 0)
                {
                    delay_confirm_anim_cnt++;
                    if (delay_confirm_anim_cnt >= 8) // 8 帧 x 121.67ms = 0.97 秒 (约 1 秒)
                    {
                        delay_confirm_anim_cnt = 0;
                        delay_confirm_anim_phase = 0; // 档位显示结束
                        seg_num = delay_minutes;      // 直接切换显示当前倒计时延时时间
                        seg_flash_en = 0;             // 保持常亮不闪烁
                    }
                }

                // 正式延时倒计时 (每 493 帧 x 121.67ms = 60.0 秒 = 1 分钟，9 分钟共 4437 帧 = 539.8 秒，彻底消除 7~8 秒延时误差)
                delay_1min_frame_cnt++;
                if (delay_1min_frame_cnt >= DELAY_1MIN_FRAMES)
                {
                    delay_1min_frame_cnt = 0;
                    if (delay_minutes > 1)
                    {
                        delay_minutes--;
                        if (delay_confirm_anim_phase == 0)
                        {
                            seg_num = delay_minutes; // 仅数码管实时更新倒计时分钟，发射波形保持发送用户确认的设定波形
                        }
                    }
                    else
                    {
                        // 倒计时结束：风机关闭，照明强制关闭，回到开机待机显示状态
                        delay_mode_active = 0;
                        delay_setting_active = 0;
                        delay_confirm_anim_phase = 0;
                        delay_confirm_anim_cnt = 0;
                        seg_flash_en = 0;
                        wind_gear = 0;
                        
                        led1_level = 1;
                        led2_level = 1;
                        led3_level = 1;
                        led4_level = 1; // 恢复 50% 待机微光 (关闭照明)
                        led5_level = 2; // 回到 4 灯 50% 基础亮度, LED5 100%
                        seg_on = 1;     // 数码管保持开机显示 0
                        seg_num = 0;
                        auto_off_frame_cnt = 0; // 重置待机 2 分钟关机计时
                        
                        // 延时结束：强制关风机(0档)且关照明(0)，发送退出延时模式结束波形
                        OneWire_SendDelayEndByState(delay_confirmed_gear, delay_confirmed_minutes, wind_mode, 0);
                    }
                }
            }
        }
        else
        {
            // 非延时模式下：若处于开机待机状态 (开机且风机 0 档且照明关)，进行 2 分钟无操作自动关机检测
            if (led5_level == 2 && wind_gear == 0 && led4_level <= 1)
            {
                auto_off_frame_cnt++;
                if (auto_off_frame_cnt >= AUTO_OFF_2MIN_FRAMES) // 986 帧 x 121.67ms = 120.0 秒 = 2.0 分钟
                {
                    auto_off_frame_cnt = 0;
                    
                    // 自动关机：LED1~4 灭，LED5 回到待机微光，数码管熄灭
                    led1_level = 0;
                    led2_level = 0;
                    led3_level = 0;
                    led4_level = 0;
                    led5_level = 1; // LED5 再次回到待机微光
                    wind_gear = 0;  // 关机时重置风机挡位状态
                    seg_on = 0;     // 关闭数码管
                    seg_num = 0;
                    seg_flash_en = 0; // 停止闪烁
                    
                    IO14 = 1;       // COM1 截止
                    IO17 = 1;       // COM2 截止
                    IO15 = 1;       // P1.5 输出高电平截止数码管
                    IO16 = 1;       // P1.6 先置高截止，交由 Timer0 10% PWM 扫描驱动
                    P2 = 0x00;      // P2 拉低消影
                    
                    // 切换发送【关机波形--新】(0xFF, 0xFF, 0xFE, 0xC7)
                    OneWire_SendPowerOff();
                }
            }
            else
            {
                auto_off_frame_cnt = 0; // 风机运行中或照明开启时，保持常开不自动关机
            }
        }
    }
}

/* ==============================================================================
 * 7. 红外遥控器键值映射与业务处理框架
 * 注：用户实测遥控器用户码 IrData[0] = 0x02，开机键码 IrData[2] = 0x04
 * ============================================================================== */
#define IR_USER_CODE            0x02    // 遥控器用户码 (IrData[0] == 0x02)
#define IR_CMD_POWER            0x04    // 遥控器【开机/关机/电源】键数据码 (IrData[2] == 0x04)
#define IR_CMD_LIGHT            0x06    // 遥控器【照明】键数据码 (IrData[2] == 0x06)
#define IR_CMD_WIND_1           0x0A    // 遥控器【风机 1 档】键数据码 (IrData[2] == 0x0A)
#define IR_CMD_WIND_2           0x0E    // 遥控器【风机 2 档】键数据码 (IrData[2] == 0x08)
#define IR_CMD_WIND_3           0x08    // 遥控器【风机 3 档】键数据码 (IrData[2] == 0x0E)
#define IR_CMD_DELAY            0x0C    // 遥控器【延时】键数据码 (预留)
#define IR_CMD_WIND_UP          0x03    // 遥控器【加风】键数据码 (预留)
#define IR_CMD_WIND_DOWN        0x01    // 遥控器【减风】键数据码 (预留)

/**
  * @brief  用户自定义红外遥控业务扩展接口 (回调函数)
  * @note   如果用户有特殊按键或需要定制业务，可直接在此函数中添加
  * @param  user_code: 遥控器用户码 (如 IrData[0])
  * @param  cmd_code:  遥控器按键数据码 (如 IrData[2])
  * @retval 1: 已在用户回调中处理完毕, 0: 未处理，继续交由系统默认框架处理
  */
uint8_t IR_User_Callback(uint8_t user_code, uint8_t cmd_code)
{
    if (user_code || cmd_code) {}
    return 0; // 默认返回 0，交由系统默认业务分发
}

/**
  * @brief  红外遥控器业务逻辑分发引擎
  * @note   非阻塞调用，与触摸按键完全同步联动，自动更新灯光、数码管与单线波形
  */
void IR_Remote_Process(void)
{
    uint8_t user_code = IrData[0];
    uint8_t cmd = IrData[2];

    // 1. 用户码匹配校验 (允许 0x02 用户码或通用码)
    if (user_code != IR_USER_CODE && user_code != 0x01 && user_code != 0x00)
    {
        return;
    }

    // 2. 优先调用用户自定义回调钩子
    if (IR_User_Callback(user_code, cmd))
    {
        return;
    }

    // 3. 开机状态下任何有效遥控按键均清零 2 分钟无操作自动关机计时器
    if (led5_level == 2)
    {
        auto_off_frame_cnt = 0;
    }

    // 4. 【关机状态绝对保护】：在关机状态下除电源键 (user_code==0x02 && cmd==0x04) 开机外，屏蔽其他所有按键
    if (led5_level != 2)
    {
        if (cmd == IR_CMD_POWER) // cmd == 0x04: 触发开机
        {
            KEY5_User_Process(); // 触发开机：点亮4灯与数码管0，发送【开机波形--新】(0xFF, 0xFF, 0xEE, 0xB7)
        }
        return;
    }

    // 5. 开机状态下的红外遥控业务分发
    switch (cmd)
    {
        case IR_CMD_POWER: // cmd == 0x04: 开机状态下按电源键触发关机
            KEY5_User_Process(); // 触发关机：熄灭4灯，LED5微光，发送【关机波形--新】(0xFF, 0xFF, 0xFE, 0xC7)
            break;

        case IR_CMD_DELAY:
            // 遥控【延时】键：模拟 KEY1 延时逻辑
            if (wind_gear > 0)
            {
                if (delay_mode_active == 0)
                {
                    delay_mode_active = 1;
                    delay_setting_active = 1;
                    delay_confirm_anim_phase = 0;
                    delay_confirm_anim_cnt = 0;
                    delay_minutes = 9;
                    delay_3s_frame_cnt = 0;
                    delay_1min_frame_cnt = 0;
                    led1_level = 2;
                    seg_on = 1;
                    seg_num = 9;
                    seg_flash_en = 1;
                    LED_Reset_Flash();
                    OneWire_SendDelayModeByState(wind_gear, delay_minutes, wind_mode, 1, (led4_level == 2));
                }
                else
                {
                    delay_mode_active = 0;
                    delay_setting_active = 0;
                    delay_confirm_anim_phase = 0;
                    delay_confirm_anim_cnt = 0;
                    seg_flash_en = 0;
                    seg_num = wind_gear;
                    led1_level = 1;
                    OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));
                }
            }
            break;

        case IR_CMD_WIND_UP:
            // 遥控【加风】键：模拟 KEY2 加风/延时调时逻辑
            if (delay_mode_active && delay_setting_active)
            {
                delay_3s_frame_cnt = 0;
                if (delay_minutes < 9) delay_minutes++;
                else                   delay_minutes = 0;
                seg_num = delay_minutes;
                seg_flash_en = 1;
                LED_Reset_Flash();
                OneWire_SendDelayModeByState(wind_gear, delay_minutes, wind_mode, 1, (led4_level == 2));
            }
            else
            {
                wind_mode = 1;
                if (wind_gear == 0)
                {
                    wind_gear = 1;
                    led2_level = 2;
                    led3_level = 1;
                    if (delay_mode_active)
                    {
                        Delay_Switch_Gear_Process();
                    }
                    else
                    {
                        seg_num = 1;
                        OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));
                    }
                }
                else if (wind_gear == 1)
                {
                    wind_gear = 2;
                    led2_level = 2;
                    led3_level = 1;
                    if (delay_mode_active)
                    {
                        Delay_Switch_Gear_Process();
                    }
                    else
                    {
                        seg_num = 2;
                        OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));
                    }
                }
                else if (wind_gear == 2)
                {
                    wind_gear = 3;
                    led2_level = 2;
                    led3_level = 1;
                    if (delay_mode_active)
                    {
                        Delay_Switch_Gear_Process();
                    }
                    else
                    {
                        seg_num = 3;
                        OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));
                    }
                }
                else // wind_gear == 3
                {
                    wind_gear = 0;
                    seg_num = 0;
                    led2_level = 1;
                    led3_level = 1;
                    if (delay_mode_active)
                    {
                        delay_mode_active = 0;
                        delay_setting_active = 0;
                        delay_confirm_anim_phase = 0;
                        delay_confirm_anim_cnt = 0;
                        seg_flash_en = 0;
                        led1_level = 1;
                    }
                    OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));
                }
            }
            break;

        case IR_CMD_WIND_DOWN:
            // 遥控【减风】键：模拟 KEY3 减风/延时调时逻辑
            if (delay_mode_active && delay_setting_active)
            {
                delay_3s_frame_cnt = 0;
                if (delay_minutes > 0) delay_minutes--;
                else                   delay_minutes = 9;
                seg_num = delay_minutes;
                seg_flash_en = 1;
                LED_Reset_Flash();
                OneWire_SendDelayModeByState(wind_gear, delay_minutes, wind_mode, 1, (led4_level == 2));
            }
            else
            {
                wind_mode = 0;
                if (wind_gear == 0 || wind_gear == 3)
                {
                    if (wind_gear == 0)
                    {
                        wind_gear = 3;
                        led3_level = 2;
                        led2_level = 1;
                        if (delay_mode_active)
                        {
                            Delay_Switch_Gear_Process();
                        }
                        else
                        {
                            seg_num = 3;
                            OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));
                        }
                    }
                    else
                    {
                        wind_gear = 2;
                        led3_level = 2;
                        led2_level = 1;
                        if (delay_mode_active)
                        {
                            Delay_Switch_Gear_Process();
                        }
                        else
                        {
                            seg_num = 2;
                            OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));
                        }
                    }
                }
                else if (wind_gear == 2)
                {
                    wind_gear = 1;
                    led3_level = 2;
                    led2_level = 1;
                    if (delay_mode_active)
                    {
                        Delay_Switch_Gear_Process();
                    }
                    else
                    {
                        seg_num = 1;
                        OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));
                    }
                }
                else // wind_gear == 1
                {
                    wind_gear = 0;
                    seg_num = 0;
                    led3_level = 1;
                    led2_level = 1;
                    if (delay_mode_active)
                    {
                        delay_mode_active = 0;
                        delay_setting_active = 0;
                        delay_confirm_anim_phase = 0;
                        delay_confirm_anim_cnt = 0;
                        seg_flash_en = 0;
                        led1_level = 1;
                    }
                    OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));
                }
            }
            break;

        case IR_CMD_LIGHT:
            // 遥控【照明】键：模拟 KEY4 照明逻辑
            if (led4_level == 1)      led4_level = 2;
            else if (led4_level == 2) led4_level = 1;
            else                      led4_level = 2;

            if (delay_mode_active)
            {
                if (delay_setting_active)
                {
                    OneWire_SendDelayModeByState(wind_gear, delay_minutes, wind_mode, 1, (led4_level == 2));
                }
                else
                {
                    OneWire_SendDelayModeByState(wind_gear, delay_confirmed_minutes, wind_mode, 0, (led4_level == 2));
                }
            }
            else
            {
                OneWire_SendNormalWaveform(wind_gear, wind_mode, (led4_level == 2));
            }
            break;

        case IR_CMD_WIND_1: // cmd == 0x0A: 风机 1 档直达
            wind_mode = 0;
            wind_gear = 1;
            led2_level = 1; // 加风键 50% 亮度
            led3_level = 2; // 减风键 100% 满亮度
            if (delay_mode_active)
            {
                if (delay_setting_active)
                {
                    delay_confirmed_gear = 1;
                    OneWire_SendDelayModeByState(wind_gear, delay_minutes, wind_mode, 1, (led4_level == 2));
                }
                else
                {
                    Delay_Switch_Gear_Process();
                }
            }
            else
            {
                seg_num = 1;
                if (led4_level == 2) OneWire_SendPowerOnAndWind1_LightOn(); // (0xFF, 0xEC, 0xCE, 0x84)
                else                 OneWire_SendPowerOnAndWind1();         // (0xFF, 0xFC, 0xDE, 0xA4)
            }
            break;

        case IR_CMD_WIND_2: // cmd == 0x0E: 风机 2 档直达
            wind_mode = 1;
            wind_gear = 2;
            led2_level = 2;
            led3_level = 1;
            if (delay_mode_active)
            {
                if (delay_setting_active)
                {
                    delay_confirmed_gear = 2;
                    OneWire_SendDelayModeByState(wind_gear, delay_minutes, wind_mode, 1, (led4_level == 2));
                }
                else
                {
                    Delay_Switch_Gear_Process();
                }
            }
            else
            {
                seg_num = 2;
                if (led4_level == 2) OneWire_SendPowerOnAndWind2_LightOn(); // (0xFF, 0xED, 0xCE, 0x85)
                else                 OneWire_SendPowerOnAndWind2();         // (0xFF, 0xFD, 0xDE, 0xA5)
            }
            break;

        case IR_CMD_WIND_3: // cmd == 0x08: 风机 3 档直达
            wind_mode = 1;
            wind_gear = 3;
            led2_level = 2;
            led3_level = 1;
            if (delay_mode_active)
            {
                if (delay_setting_active)
                {
                    delay_confirmed_gear = 3;
                    OneWire_SendDelayModeByState(wind_gear, delay_minutes, wind_mode, 1, (led4_level == 2));
                }
                else
                {
                    Delay_Switch_Gear_Process();
                }
            }
            else
            {
                seg_num = 3;
                if (led4_level == 2) OneWire_SendPowerOnAndWind3_LightOn(); // (0xFF, 0xEE, 0xCE, 0x86)
                else                 OneWire_SendPowerOnAndWind3();         // (0xFF, 0xFE, 0xDE, 0xA6)
            }
            break;

        default:
            // 其他未定义键值，用户可在 IR_User_Callback 中扩展
            break;
    }
}

/* 内部 1/4 VDD 电源电压监测阈值 (基于内部 2.4V 基准: ADC = VDD / 9.6V * 4096) */
#define VDD_ADC_BROWNOUT        1720    // 断电掉电立刻关断门限 (~4.03V)：早于 LED 熄灭电压提前锁死关断
#define VDD_ADC_POWER_GOOD      1840    // 供电稳定门限 (~4.31V)：高于断电灭灯后电容空载回弹电压

/**
  * @brief  实时断电掉电检测与残余电荷防闪烁锁死保护
  * @note   专门解决“开灯+3档风机”大负载断电时：12V照明灯先拉低电压致按键熄灭，随后照明灯低压截止脱落、
  *         电源电容空载电压回弹至 3.5V~4.1V 导致所有按键二次导通闪烁一下（残余放电）的问题。
  */
static void PowerDown_Brownout_Check(void)
{
    if (BSP_Get_VDD_ADC() < VDD_ADC_BROWNOUT)
    {
        // 连续 3 次采样确认 VDD 跌落 (< 4.03V)，滤除单次转换噪声
        if (BSP_Get_VDD_ADC() < VDD_ADC_BROWNOUT && BSP_Get_VDD_ADC() < VDD_ADC_BROWNOUT)
        {
            uint8_t recover_cnt = 0;

            // 1. 立即硬件级切断所有定时器扫描与引脚输出，强制所有按键与数码管彻底全灭
            ET0 = 0;
            TR0 = 0;
            ET2 = 0;
            TR2 = 0;
            P2 = 0x00;
            IO14 = 1;
            IO15 = 1;
            IO16 = 1;
            IO17 = 1;
            P51 = 0;
            KEY_LED_ALL_OFF();

            // 2. 原地锁死在全灭状态，直至电容残余电荷彻底耗尽归零，
            //    即便灭灯后电容电压回弹 (< 4.31V)，也绝对不会退出锁死或点亮任何一颗 LED
            TH1 = 0;
            TL1 = 0;
            TF1 = 0;
            while (recover_cnt < 4)
            {
                WDTCON |= 0x10;
                P2 = 0x00;
                IO14 = 1;
                IO15 = 1;
                IO16 = 1;
                IO17 = 1;
                if (BSP_Get_VDD_ADC() < VDD_ADC_POWER_GOOD)
                {
                    recover_cnt = 0;
                    TH1 = 0;
                    TL1 = 0;
                    TF1 = 0;
                }
                else if (TF1)
                {
                    TF1 = 0;
                    recover_cnt++;
                }
            }

            // 3. 若为极短暂断电后重新上电恢复 (> 4.31V 持续稳定 > 315ms)，安全恢复至待机状态
            led1_level = 0;
            led2_level = 0;
            led3_level = 0;
            led4_level = 0;
            led5_level = 1;
            wind_gear = 0;
            wind_mode = 1;
            seg_on = 0;
            seg_num = 0;
            seg_flash_en = 0;
            delay_mode_active = 0;
            delay_setting_active = 0;
            delay_confirm_anim_phase = 0;
            delay_confirm_anim_cnt = 0;
            BSP_Timer0_Init();
            OneWire_Timer_Init();
            OneWire_SetCurrentFrame(0xFF, 0xFF, 0xFE, 0xC7);
        }
    }
}

/**
  * @brief This function implements main function.
  * @note 
  * @param
  */
void main(void)
{	
    uint8_t power_on_frames = 0;

    IcResourceInit();
    BSP_GPIO_Init();
    BSP_Timer0_Init();
    BSP_Timer1_Init();
    
    // 1. 初始瞬间强制保持全灭且单线静默，持续监测 VDD 必须连续稳定高于 4.31V 达 157ms：
    //    若为拔电断电过程的电容残余电荷回弹复位 (VDD < 4.31V)，在此循环中永久锁死全灭直至电量放尽，杜绝任何闪烁
    led1_level = 0;
    led2_level = 0;
    led3_level = 0;
    led4_level = 0;
    led5_level = 0;
    seg_on = 0;
    seg_num = 0;
    seg_flash_en = 0;
    IO14 = 1;
    IO17 = 1;
    IO15 = 1;
    IO16 = 1;
    P2 = 0x00;

    // 初始化触摸按键
    TouchKeyInit();

    TH1 = 0;
    TL1 = 0;
    TF1 = 0;
    power_on_frames = 0;
    while (power_on_frames < 2)
    {
        WDTCON |= 0x10;
        if (BSP_Get_VDD_ADC() < VDD_ADC_POWER_GOOD)
        {
            power_on_frames = 0;
            TH1 = 0;
            TL1 = 0;
            TF1 = 0;
        }
        else if (TF1)
        {
            TF1 = 0;
            power_on_frames++;
        }
    }

    // 2. 供电稳定确认为正常插电后：先点亮所有符号 (LED1~LED5 满亮 + 数码管显示 8)，此时单线 P5.1 仍保持静默，确保【灯光先亮】
    led1_level = 2;
    led2_level = 2;
    led3_level = 2;
    led4_level = 2;
    led5_level = 2;
    seg_on = 1;
    seg_num = 8; // 数码管显示 8 (全段点亮)
    seg_flash_en = 0;

    // 保持所有符号全亮先行持续约 236ms (3 个 Timer1 溢出周期: 3 x 78.64ms = 235.9ms)，再启动单线通讯触发蜂鸣器【后响】
    TH1 = 0;
    TL1 = 0;
    TF1 = 0;
    power_on_frames = 0;
    while (power_on_frames < 3)
    {
        WDTCON |= 0x10;
        PowerDown_Brownout_Check();
        if (TF1)
        {
            TF1 = 0;
            power_on_frames++;
        }
    }

    // 3. 灯光已稳定点亮后，启动 Timer2 单线波形发送初始基准帧 (0xFF, 0xFF, 0xFE, 0xC7)，主控板接收后“滴”一声
    OneWire_Timer_Init();
    OneWire_SetCurrentFrame(0xFF, 0xFF, 0xFE, 0xC7);

    // 继续保持全亮 6 帧 (6 x 121.67ms = 730ms，合计点亮 236ms + 730ms = 966ms ≈ 1 秒)
    power_on_frames = 0;
    g_frame_120ms_tick = 0;
    while (power_on_frames < 6)
    {
        WDTCON |= 0x10;
        PowerDown_Brownout_Check();
        if (g_frame_120ms_tick > 0)
        {
            g_frame_120ms_tick = 0;
            power_on_frames++;
        }
    }

    // 4. 自检 1 秒结束，进入正常关机待机模式 (仅电源键 LED5 微光待机，其余符号与数码管全灭)
    led1_level = 0;
    led2_level = 0;
    led3_level = 0;
    led4_level = 0;
    led5_level = 1;
    seg_on = 0;
    seg_num = 0;
    seg_flash_en = 0;

    // 清除自检期间可能残留的触摸或红外状态，重新开启新一轮触摸扫描
    SOCAPI_TouchKeyStatus &= 0x7F;
    exKeyValueFlag = 0;
    key_locked = 0;
    release_cnt = 0;
    bIrReceivedFlag = 0;
    TouchKeyRestart();
    
    /*****MainLoop*****/
    while(1)
    {
        WDTCON |= 0x10; // 喂狗，防止脱机时看门狗超时复位

        // 0. 实时断电掉电电压监测 (一旦 VDD < 4.03V 立即硬件级锁死全灭，彻底消除灭灯后电容电压回弹引起的残余放电闪烁)
        PowerDown_Brownout_Check();

        /***User program***/
        // 1. 触摸按键实时检测处理
        if (SOCAPI_TouchKeyStatus & 0x80)
        {
            /* 清除扫描完成标志位 */
            SOCAPI_TouchKeyStatus &= 0x7F;
            
            /* 读取触控按键键值 */
            exKeyValueFlag = TouchKeyScan();
            
            /* 执行按键业务逻辑 (更新全局状态) */
            KEYCode();
            
            /* 启动下一次触摸扫描转换 */
            TouchKeyRestart();
        }
        
        // 2. 红外遥控指令实时检测处理 (非阻塞轮询，与触控按键全功能联动)
        if (bIrReceivedFlag)
        {
            bIrReceivedFlag = 0; // 清除红外接收完成标志
            IR_Remote_Process(); // 执行红外遥控业务逻辑
        }

        // 3. 延时模式 3 秒调节窗口与分钟倒计时时钟处理
        Delay_Mode_Tick_Process();
    }
}


