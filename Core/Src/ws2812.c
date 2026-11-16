/**
  ******************************************************************************
  * @file    ws2812.c
  * @brief   WS2812 驱动（SPI6 移位寄存器模拟归零码）
  *
  * 设计要点：不写死"每位用几个 SPI 位"，而是开机读一次 SPI6 的实际频率，
  * 再挑一个能让 T0H/T1H 同时落在 WS2812 规格内的编码方式。
  * 这样即使有人改了 SPI 分频，也不会出现"全部被判成 1、整灯发白"的情况——
  * 找不到合规配置时函数返回错误、灯保持熄灭，而不是乱亮。
  *
  * 规格（WS2812B）：T0H 250~550 ns，T1H 650~950 ns，
  *                  T0L 700~1000 ns，T1L 300~600 ns，位周期 1.0~1.6 µs
  ******************************************************************************
  */

#include "ws2812.h"

#ifndef WS2812_UNIT_TEST
#include <spi.h>
#endif

/* ---------------- 硬件连接：PA7 = SPI6_MOSI ---------------- */
#define WS2812_PORT         GPIOA
#define WS2812_PIN          GPIO_PIN_7

#define WS2812_MAX_BITS     24u                     /* 每位最多用 24 个 SPI 位 */
#define WS2812_MAX_LEN      (3u * WS2812_MAX_BITS)  /* 24 位 × 3 字节 = 72 */

/* 通道顺序：灯珠不同可能是 R,G,B 或 G,R,B，见 ws2812.h 的说明 */
#if (WS2812_CHANNEL_ORDER == WS2812_ORDER_GRB)
static const uint8_t k_order[3] = {1U, 0U, 2U};     /* G, R, B */
#else
static const uint8_t k_order[3] = {0U, 1U, 2U};     /* R, G, B */
#endif

static uint8_t s_frame[WS2812_MAX_LEN];
static uint8_t s_rgb[3];
static uint8_t s_bits;          /* 每个灯珠位用几个 SPI 位 */
static uint8_t s_n0;            /* "0" 码高电平占几个 SPI 位 */
static uint8_t s_n1;            /* "1" 码高电平占几个 SPI 位 */
static uint8_t s_ready;         /* 初始化成功标志 */

/* ============================ 纯逻辑部分 ============================ */

/**
 * @brief 根据实际 SPI 频率挑选编码方式
 * @retval 1 找到；0 找不到（频率过低/过高，宁可不亮也不要乱亮）
 */
static uint8_t ws2812_choose(uint32_t f_spi, uint8_t *bits, uint8_t *n0, uint8_t *n1)
{
    uint32_t t_ns;
    uint32_t best_delta = 0xFFFFFFFFUL;
    uint8_t n, best_n = 0U, best_n0 = 0U, best_n1 = 0U;

    if (f_spi < 1000000UL)
    {
        return 0U;
    }
    t_ns = (1000000000UL + f_spi / 2U) / f_spi;     /* 一个 SPI 位的纳秒数 */

    for (n = 3U; n <= WS2812_MAX_BITS; n++)
    {
        uint32_t period = (uint32_t)n * t_ns;
        uint32_t h0, h1, l0, l1;

        if ((period < 1000UL) || (period > 1600UL))
        {
            continue;                               /* 位周期要在 1.0~1.6 µs */
        }

        h0 = (400UL + t_ns / 2U) / t_ns;            /* 目标 T0H = 0.4 µs */
        h1 = (800UL + t_ns / 2U) / t_ns;            /* 目标 T1H = 0.8 µs */
        if ((h0 < 1U) || (h1 <= h0) || (h1 >= n))
        {
            continue;
        }

        l0 = ((uint32_t)n - h0) * t_ns;
        l1 = ((uint32_t)n - h1) * t_ns;

        /* 决定"0/1"的是高电平宽度，这两项必须严格在窗内 */
        if ((h0 * t_ns < 250UL) || (h0 * t_ns > 550UL))
        {
            continue;
        }
        if ((h1 * t_ns < 650UL) || (h1 * t_ns > 950UL))
        {
            continue;
        }
        /* 低电平只需要足够把两位隔开；位周期已由上面的 1.0~1.6 µs 限死 */
        if ((l0 < 300UL) || (l1 < 300UL))
        {
            continue;
        }

        /* 多个 n 都合规时，取位周期最接近 1.25 µs 的那个 */
        {
            uint32_t delta = (period > 1250UL) ? (period - 1250UL) : (1250UL - period);
            if (delta < best_delta)
            {
                best_delta = delta;
                best_n = n;
                best_n0 = (uint8_t)h0;
                best_n1 = (uint8_t)h1;
            }
        }
    }

    if (best_n == 0U)
    {
        return 0U;
    }
    *bits = best_n;
    *n0 = best_n0;
    *n1 = best_n1;
    return 1U;
}

/**
 * @brief 把 R/G/B 编码成 SPI 字节流（高电平位数按 n0/n1 展开）
 * @retval 编码后的字节数，正常为 3*bits
 */
static uint16_t ws2812_encode(const uint8_t *rgb, uint8_t bits, uint8_t n0, uint8_t n1,
                              uint8_t *dst)
{
    uint32_t acc = 0U;
    uint32_t cnt = 0U;
    uint16_t len = 0U;
    uint8_t ch, b, k;

    for (ch = 0U; ch < 3U; ch++)
    {
        uint8_t v = rgb[k_order[ch]];

        for (b = 0U; b < 8U; b++)
        {
            uint8_t ones = ((v & (0x80U >> b)) != 0U) ? n1 : n0;

            for (k = 0U; k < bits; k++)
            {
                acc = (acc << 1) | ((k < ones) ? 1U : 0U);
                cnt++;
                if (cnt == 8U)
                {
                    dst[len++] = (uint8_t)acc;
                    acc = 0U;
                    cnt = 0U;
                }
            }
        }
    }
    return len;     /* 24*bits 一定是 8 的倍数，不会有余数 */
}

/* ============================ 硬件部分 ============================ */

#ifndef WS2812_UNIT_TEST

/** 推算 SPI6 的实际波特率（内核时钟取 D3PCLK1 = APB4） */
static uint32_t ws2812_spi_hz(void)
{
    uint32_t hclk = HAL_RCC_GetHCLKFreq();
    uint32_t d3pre = (RCC->D3CFGR & RCC_D3CFGR_D3PPRE_Msk) >> RCC_D3CFGR_D3PPRE_Pos;
    uint32_t src = (RCC->D3CCIPR & RCC_D3CCIPR_SPI6SEL_Msk) >> RCC_D3CCIPR_SPI6SEL_Pos;
    uint32_t apb4;
    uint32_t mbr;

    if (src != 0U)
    {
        return 0U;                                  /* 只支持时钟源 D3PCLK1 */
    }

    apb4 = (d3pre >= 4U) ? (hclk >> (d3pre - 3U)) : hclk;

    mbr = (uint32_t)(hspi6.Init.BaudRatePrescaler >> 28);   /* 分频 = 2 << mbr */
    return apb4 / (2UL << mbr);
}

/** 把 PA7 切回 SPI 复用功能 */
static void ws2812_line_af(void)
{
    GPIO_InitTypeDef g = {0};

    g.Pin = WS2812_PIN;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    g.Alternate = GPIO_AF8_SPI6;
    HAL_GPIO_Init(WS2812_PORT, &g);
}

/** 把 PA7 切成推挽输出并拉低：发送结束后给灯珠一个确定的低电平 */
static void ws2812_line_low(void)
{
    GPIO_InitTypeDef g = {0};

    HAL_GPIO_WritePin(WS2812_PORT, WS2812_PIN, GPIO_PIN_RESET);
    g.Pin = WS2812_PIN;
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(WS2812_PORT, &g);
}

uint8_t ws2812_init(void)
{
    uint32_t f;
    uint8_t bits, n0, n1;

    s_ready = 0U;
    if (hspi6.Instance != SPI6)
    {
        return WS2812_ERR_SPI;                      /* MX_SPI6_Init 还没跑 */
    }

    f = ws2812_spi_hz();
    if (f == 0U)
    {
        return WS2812_ERR_CLK;
    }
    if (ws2812_choose(f, &bits, &n0, &n1) == 0U)
    {
        return WS2812_ERR_RATE;                     /* 这个频率下编不出合规波形 */
    }

    s_bits = bits;
    s_n0 = n0;
    s_n1 = n1;
    s_rgb[0] = 0U;
    s_rgb[1] = 0U;
    s_rgb[2] = 0U;
    s_ready = 1U;

    return ws2812_show();
}

void ws2812_set_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    s_rgb[0] = r;
    s_rgb[1] = g;
    s_rgb[2] = b;
}

uint8_t ws2812_show(void)
{
    uint16_t len;
    uint8_t ret;

    if (s_ready == 0U)
    {
        return WS2812_ERR_NOT_INIT;
    }

    len = (uint16_t)(3U * s_bits);
    (void)ws2812_encode(s_rgb, s_bits, s_n0, s_n1, s_frame);

    ws2812_line_af();
    ret = (HAL_SPI_Transmit(&hspi6, s_frame, len, 10U) == HAL_OK)
              ? WS2812_OK : WS2812_ERR_SPI;
    ws2812_line_low();

    return ret;
}

void ws2812_off(void)
{
    s_rgb[0] = 0U;
    s_rgb[1] = 0U;
    s_rgb[2] = 0U;
    (void)ws2812_show();
}

void ws2812_selftest(void)
{
    static const uint8_t seq[4][3] =
    {
        {64U,  0U,  0U},        /* 红 */
        { 0U, 64U,  0U},        /* 绿 */
        { 0U,  0U, 64U},        /* 蓝 */
        {64U, 64U, 64U},        /* 白 */
    };
    uint8_t i;

    for (i = 0U; i < 4U; i++)
    {
        ws2812_set_rgb(seq[i][0], seq[i][1], seq[i][2]);
        (void)ws2812_show();
        HAL_Delay(1200U);
    }
    ws2812_off();
}

uint32_t ws2812_debug_spi_hz(void)
{
    return ws2812_spi_hz();
}

#endif /* WS2812_UNIT_TEST */

uint8_t ws2812_debug_bits_per_bit(void)
{
    return s_bits;
}

uint8_t ws2812_debug_zero_high_bits(void)
{
    return s_n0;
}

uint8_t ws2812_debug_one_high_bits(void)
{
    return s_n1;
}
