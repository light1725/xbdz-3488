#ifndef __LED_H__
#define __LED_H__

#include "BSP.h"

// 5 颗 LED 独立亮度级别 (0: 灭, 1: 50% 亮度, 2: 100% 亮度)
extern unsigned char led1_level;
extern unsigned char led2_level;
extern unsigned char led3_level;
extern unsigned char led4_level;
extern unsigned char led5_level;

// 数码管使能与数字控制 (P1.5 为选通端，P2 为段选)
extern unsigned char seg_on;       // 0: 关, 1: 开
extern unsigned char seg_num;      // 当前显示的数字 (默认0)
extern unsigned char seg_flash_en; // 数码管 500ms 闪烁使能 (0: 关, 1: 开)

// 关机待机微光 PWM 分频周期与导通等级 (默认 1/28 ≈ 3.6% 占空比微光，降低关机待机功率至 < 0.45W)
#define STANDBY_PWM_PERIOD          28
#define STANDBY_BRIGHTNESS_LEVEL    1

// 延时按键 (LED1) 独立亮度平衡参数：单相位 500us 内仅导通 330us (66%)，消除硬件并联电流偏大导致比其他按键亮的问题
#define LED1_ON_TIME_US             330
#define LED1_OFF_TIME_US            (500 - LED1_ON_TIME_US)
#define T0_RELOAD_LED1_ON           (65536 - (LED1_ON_TIME_US * 10))
#define T0_RELOAD_LED1_OFF          (65536 - (LED1_OFF_TIME_US * 10))

// 数码管显示数字0的引脚定义 (P2.0, P2.1, P2.2, P2.3, P2.4, P2.7 为高电平: 0x9F; P2.6 为低电平保证该 LED 绝对不导通)
#define LED_SEG_0    (GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_7)

// 数码管显示数字1的引脚定义 (P2.3, P2.4 为高电平: 0x18; P2.0, P2.1, P2.2, P2.6, P2.7 为低电平保证此5个 LED 绝对不导通)
#define LED_SEG_1    (GPIO_PIN_3 | GPIO_PIN_4)

// 数码管显示数字2的引脚定义 (P2.0, P2.2, P2.3, P2.6, P2.7 为高电平: 0xCD; P2.1, P2.4 为低电平保证此2个 LED 绝对不导通)
#define LED_SEG_2    (GPIO_PIN_0 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_6 | GPIO_PIN_7)

// 数码管显示数字3的引脚定义 (P2.0, P2.2, P2.3, P2.4, P2.6 为高电平: 0x5D; P2.1, P2.7 为低电平保证此2个 LED 绝对不导通)
#define LED_SEG_3    (GPIO_PIN_0 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_6)

// 数码管显示数字4的引脚定义 (P2.1, P2.3, P2.4, P2.6 为高电平: 0x5A; P2.0, P2.2, P2.7 为低电平保证此3个 LED 绝对不导通)
#define LED_SEG_4    (GPIO_PIN_1 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_6)

// 数码管显示数字5的引脚定义 (P2.0, P2.1, P2.2, P2.4, P2.6 为高电平: 0x57; P2.3, P2.7 为低电平保证此2个 LED 绝对不导通)
#define LED_SEG_5    (GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_4 | GPIO_PIN_6)

// 数码管显示数字6的引脚定义 (P2.0, P2.1, P2.2, P2.4, P2.6, P2.7 为高电平: 0xD7; P2.3 为低电平保证该 LED 绝对不导通)
#define LED_SEG_6    (GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_4 | GPIO_PIN_6 | GPIO_PIN_7)

// 数码管显示数字7的引脚定义 (P2.1, P2.2, P2.3, P2.4 为高电平: 0x1E; P2.0, P2.6, P2.7 为低电平保证此3个 LED 绝对不导通)
#define LED_SEG_7    (GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4)

// 数码管显示数字8的引脚定义 (P2.0, P2.1, P2.2, P2.3, P2.4, P2.6, P2.7 为高电平: 0xDF)
#define LED_SEG_8    (GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_6 | GPIO_PIN_7)

// 数码管显示数字9的引脚定义 (P2.0, P2.1, P2.2, P2.3, P2.4, P2.6 为高电平: 0x5F; P2.7 为低电平保证该 LED 绝对不导通)
#define LED_SEG_9    (GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_6)

// LED 矩阵动态扫描刷新函数 (在定时器中断中持续调用，实现 4 灯与数码管完全独立去耦合显示)
void LED_Display_Scan(void);

// 重置数码管 500ms 闪烁相位 (确保切换数字时立即点亮满半周期)
void LED_Reset_Flash(void);

// LED 控制函数 (兼容调用)
void KEY_LED1_ON(void);
void KEY_LED1_OFF(void);

void KEY_LED2_ON(void);
void KEY_LED2_OFF(void);

void KEY_LED3_ON(void);
void KEY_LED3_OFF(void);

void KEY_LED4_ON(void);
void KEY_LED4_OFF(void);

void KEY_LED5_ON(void);
void KEY_LED5_OFF(void);

// 全局控制
void KEY_LED_ALL_ON(void);
void KEY_LED_ALL_OFF(void);

#endif /* __LED_H__ */


