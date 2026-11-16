/**
  ******************************************************************************
  * @file    ws2812.h
  * @brief   WS2812 驱动（SPI6 + 移位寄存器模拟归零码）
  *
  * 与现有 spi_led.c 并存，互不干扰：
  *   - spi_led.c 保持原样未改动
  *   - 本文件是独立实现，函数前缀统一为 ws2812_
  *   - 两者都占用 hspi6，同一时刻只能调用其中一个
  ******************************************************************************
  */
#ifndef __WS2812_H
#define __WS2812_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ---------------- 通道顺序 ----------------
 * 灯珠型号不同，线上顺序可能是 R,G,B 也可能是 G,R,B。不确定时：
 *   1. 先按默认（RGB）编译烧录；
 *   2. 调用 ws2812_selftest()；
 *   3. 第 1 段（本该是纯红）如果亮的是绿色，就改成 WS2812_ORDER_GRB 再烧一次。
 * 顺序搞错只会让红绿互换，绝不会变成白色——白色一定意味着时序错了。 */
#define WS2812_ORDER_RGB        0
#define WS2812_ORDER_GRB        1
#ifndef WS2812_CHANNEL_ORDER
#define WS2812_CHANNEL_ORDER    WS2812_ORDER_RGB
#endif

/* 返回码 */
#define WS2812_OK               0       /* 成功 */
#define WS2812_ERR_CLK          1       /* SPI 时钟源不是 D3PCLK1，无法推算频率 */
#define WS2812_ERR_RATE         2       /* 当前 SPI 频率下找不到合规的编码位宽 */
#define WS2812_ERR_NOT_INIT     3       /* 未调用 ws2812_init */
#define WS2812_ERR_SPI          4       /* HAL_SPI_Transmit 失败 */

/* 初始化：读取实际 SPI 频率，自动挑选每个灯珠位用几个 SPI 位，
 * 并顺带把灯熄灭。返回 WS2812_OK 才算成功。 */
uint8_t ws2812_init(void);

/* 设置颜色（逻辑顺序 R,G,B，0..255）。只写缓冲，需再调用 ws2812_show() */
void ws2812_set_rgb(uint8_t r, uint8_t g, uint8_t b);

/* 编码并发送一帧。两次调用之间请间隔 1 ms 以上（复位需要 >280 µs 低电平） */
uint8_t ws2812_show(void);

/* 熄灭 */
void ws2812_off(void);

/* 通道自检：红 / 绿 / 蓝 / 白 各亮 1.2 s，用来判断上面那个顺序宏该选哪个 */
void ws2812_selftest(void);

/* 调试用：实际 SPI 频率、每位用几个 SPI 位、以及 0/1 码的高电平位数 */
uint32_t ws2812_debug_spi_hz(void);
uint8_t  ws2812_debug_bits_per_bit(void);
uint8_t  ws2812_debug_zero_high_bits(void);
uint8_t  ws2812_debug_one_high_bits(void);

#ifdef __cplusplus
}
#endif

#endif /* __WS2812_H */
