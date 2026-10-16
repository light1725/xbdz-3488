//*************************************************************************************************
//  Copyright (c)   深圳市赛元微电子股份有限公司
//  文件名称:  S_TouchKeyCFG.h
//  模块功能:  触控键配置文件 (采用折半查表法分级标定灵敏度)
//  版本:      V0.2
//*************************************************************************************************
#ifndef __S_TOUCHKEYCFG_H__
#define __S_TOUCHKEYCFG_H__

#define SOCAPI_SET_TOUCHKEY_TOTAL       5
#define SOCAPI_SET_TOUCHKEY_CHANNEL     0x000000F8
#define SOCAPI_SET_TOUCHKEY_CHANNEL2    0x00000000

/* ================================================================================================
 * 【折半查表法：触控灵敏度分级表】
 * 原理：手指触发阈值 (FINGER_THRESHOLD) 越大，灵敏度越低（越抗误触）；阈值越小，灵敏度越高。
 *       以当前高灵敏度阈值 [L=1.00x] 为下界，翻倍阈值 [R=2.00x] 为上界，采用折半法建立查表：
 *
 *   - 档位 1 (1.00x 下界, 灵敏度偏高):     TK3=50,  TK4=70,  TK5=45,  TK6=44,  TK7=56,  NOISE=20
 *   - 档位 2 (1.25x 左折半, 灵敏度微降):   TK3=62,  TK4=88,  TK5=56,  TK6=55,  TK7=70,  NOISE=25
 *   - 档位 3 (1.50x 初次折半中点):         TK3=75,  TK4=105, TK5=68,  TK6=66,  TK7=84,  NOISE=30
 *   - 档位 4 (1.75x 二次右折半):           TK3=88,  TK4=122, TK5=79,  TK6=77,  TK7=98,  NOISE=35
 *   - 档位 5 (1.90x 三次右折半 [当前选中]): TK3=95,  TK4=133, TK5=86,  TK6=84,  TK7=106, NOISE=38
 *   - 档位 6 (2.00x 上界, 灵敏度较低):     TK3=100, TK4=140, TK5=90,  TK6=88,  TK7=112, NOISE=40
 *   - 档位 7 (3.00x 强抗扰, 需用力按压):   TK3=150, TK4=210, TK5=135, TK6=132, TK7=168, NOISE=55
 *
 * 调试方法：
 *   因档位 4 (1.75x) 下使用铜柱尖端仅“非常偶尔”触发，说明 1.75x 已极为接近临界上界，仅差约 8% 余量。
 *   在 [1.75x, 2.00x] 区间进一步折半取【档位 5 (1.90x)】，各通道阈值上调 +7~+11，并将连续确认次数 CONFIRMTOUCHCNT 提至 7，
 *   彻底切除铜柱尖端偶发极值触发，同时保持手指正常按压手感。
 * ================================================================================================ */
#define TOUCH_SENSITIVITY_LEVEL         5

#if (TOUCH_SENSITIVITY_LEVEL == 1)
    /* 档位 1: 1.00x (原高灵敏度下界) */
    #define TK_NOISE_THRESHOLD          20
    #define TK3_TH_H  0x00
    #define TK3_TH_L  0x32  /* 50 */
    #define TK4_TH_H  0x00
    #define TK4_TH_L  0x46  /* 70 */
    #define TK5_TH_H  0x00
    #define TK5_TH_L  0x2D  /* 45 */
    #define TK6_TH_H  0x00
    #define TK6_TH_L  0x2C  /* 44 */
    #define TK7_TH_H  0x00
    #define TK7_TH_L  0x38  /* 56 */

#elif (TOUCH_SENSITIVITY_LEVEL == 2)
    /* 档位 2: 1.25x (左半区折半点：比原值略降灵敏度) */
    #define TK_NOISE_THRESHOLD          25
    #define TK3_TH_H  0x00
    #define TK3_TH_L  0x3E  /* 62 */
    #define TK4_TH_H  0x00
    #define TK4_TH_L  0x58  /* 88 */
    #define TK5_TH_H  0x00
    #define TK5_TH_L  0x38  /* 56 */
    #define TK6_TH_H  0x00
    #define TK6_TH_L  0x37  /* 55 */
    #define TK7_TH_H  0x00
    #define TK7_TH_L  0x46  /* 70 */

#elif (TOUCH_SENSITIVITY_LEVEL == 3)
    /* 档位 3: 1.50x (首次折半中点) */
    #define TK_NOISE_THRESHOLD          30
    #define TK3_TH_H  0x00
    #define TK3_TH_L  0x4B  /* 75  (KEY4 照明) */
    #define TK4_TH_H  0x00
    #define TK4_TH_L  0x69  /* 105 (KEY1 延时) */
    #define TK5_TH_H  0x00
    #define TK5_TH_L  0x44  /* 68  (KEY2 加风) */
    #define TK6_TH_H  0x00
    #define TK6_TH_L  0x42  /* 66  (KEY5 电源) */
    #define TK7_TH_H  0x00
    #define TK7_TH_L  0x54  /* 84  (KEY3 减风) */

#elif (TOUCH_SENSITIVITY_LEVEL == 4)
    /* 档位 4: 1.75x (二次右半区折半点) */
    #define TK_NOISE_THRESHOLD          35
    #define TK3_TH_H  0x00
    #define TK3_TH_L  0x58  /* 88  */
    #define TK4_TH_H  0x00
    #define TK4_TH_L  0x7A  /* 122 */
    #define TK5_TH_H  0x00
    #define TK5_TH_L  0x4F  /* 79  */
    #define TK6_TH_H  0x00
    #define TK6_TH_L  0x4D  /* 77  */
    #define TK7_TH_H  0x00
    #define TK7_TH_L  0x62  /* 98  */

#elif (TOUCH_SENSITIVITY_LEVEL == 5)
    /* 档位 5: 1.90x (三次右半区折半点 [1.75x ~ 2.00x]：精准滤除铜柱尖端极偶发触发) */
    #define TK_NOISE_THRESHOLD          38
    #define TK3_TH_H  0x00
    #define TK3_TH_L  0x5F  /* 95  (KEY4 照明) */
    #define TK4_TH_H  0x00
    #define TK4_TH_L  0x85  /* 133 (KEY1 延时) */
    #define TK5_TH_H  0x00
    #define TK5_TH_L  0x56  /* 86  (KEY2 加风) */
    #define TK6_TH_H  0x00
    #define TK6_TH_L  0x54  /* 84  (KEY5 电源) */
    #define TK7_TH_H  0x00
    #define TK7_TH_L  0x6A  /* 106 (KEY3 减风) */

#elif (TOUCH_SENSITIVITY_LEVEL == 6)
    /* 档位 6: 2.00x (翻倍阈值上界：低灵敏度) */
    #define TK_NOISE_THRESHOLD          40
    #define TK3_TH_H  0x00
    #define TK3_TH_L  0x64  /* 100 */
    #define TK4_TH_H  0x00
    #define TK4_TH_L  0x8C  /* 140 */
    #define TK5_TH_H  0x00
    #define TK5_TH_L  0x5A  /* 90  */
    #define TK6_TH_H  0x00
    #define TK6_TH_L  0x58  /* 88  */
    #define TK7_TH_H  0x00
    #define TK7_TH_L  0x70  /* 112 */

#else
    /* 档位 7: 3.00x (极低灵敏度，强抗干扰) */
    #define TK_NOISE_THRESHOLD          55
    #define TK3_TH_H  0x00
    #define TK3_TH_L  0x96  /* 150 */
    #define TK4_TH_H  0x00
    #define TK4_TH_L  0xD2  /* 210 */
    #define TK5_TH_H  0x00
    #define TK5_TH_L  0x87  /* 135 */
    #define TK6_TH_H  0x00
    #define TK6_TH_L  0x84  /* 132 */
    #define TK7_TH_H  0x00
    #define TK7_TH_L  0xA8  /* 168 */
#endif

unsigned int code TKCFG[17] = {0, 0, 0, 7, 10, 3000, 200, 100, 2, 1, 0, 4, 0, 1, 65535, 65535, TK_NOISE_THRESHOLD};

unsigned char code TKChannelCfg[5][8] = {
    {0x02, 0x28, 0x04, 0x08, 0x14, 0x05, TK3_TH_H, TK3_TH_L}, /* Ch0: TK3 (KEY4 照明) */
    {0x02, 0x28, 0x04, 0x08, 0x32, 0x05, TK4_TH_H, TK4_TH_L}, /* Ch1: TK4 (KEY1 延时) */
    {0x02, 0x28, 0x04, 0x08, 0x32, 0x05, TK5_TH_H, TK5_TH_L}, /* Ch2: TK5 (KEY2 加风) */
    {0x02, 0x28, 0x04, 0x08, 0x29, 0x05, TK6_TH_H, TK6_TH_L}, /* Ch3: TK6 (KEY5 电源) */
    {0x02, 0x28, 0x04, 0x08, 0x1b, 0x05, TK7_TH_H, TK7_TH_L}, /* Ch4: TK7 (KEY3 减风) */
};

#endif
