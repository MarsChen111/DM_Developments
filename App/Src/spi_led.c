#include <spi.h>
#include "../Inc/spi_led.h"
#include "cmsis_os2.h"
//
// Created by 34283 on 2026/11/16.
//
#define WS2812_LowLevel    0xC0     // 0码
#define WS2812_HighLevel   0xF0     // 1码


void bsp_led_test(void) {
    bsp_led_ctrl(255, 0, 0);
}
void bsp_led_ctrl(uint8_t r, uint8_t g, uint8_t b) {
    uint8_t txbuf[24];
    uint8_t res = 0;
    for (int i = 0; i < 8; i++)
    {
        txbuf[7-i]  = (((g>>i)&0x01) ? WS2812_HighLevel : WS2812_LowLevel)>>1;
        txbuf[15-i] = (((r>>i)&0x01) ? WS2812_HighLevel : WS2812_LowLevel)>>1;
        txbuf[23-i] = (((b>>i)&0x01) ? WS2812_HighLevel : WS2812_LowLevel)>>1;
    }
    HAL_SPI_Transmit(&hspi6, &res, 0, 0xFFFF);
    while (hspi6.State != HAL_SPI_STATE_READY)  ;
    HAL_SPI_Transmit(&hspi6, txbuf, 24, 0xFFFF);
    for (int i = 0; i < 100; i++)
    {
        HAL_SPI_Transmit(&hspi6, &res, 1, 0xFFFF);
    }
}

void bsp_led_RGB() {
    for(;;) {
        int r = 63, g = 0, b = 0;
        for (int i = 0; i < 64; i++) {
            g = i;
            bsp_led_ctrl(r, g, b);
            osDelay(20);
        }
        for (int i = 64; i > 0; i--) {
            r = i;
            bsp_led_ctrl(r, g, b);
            osDelay(20);
        }
        for (int i = 0; i < 64; i++) {
            b = i;
            bsp_led_ctrl(r, g, b);
            osDelay(20);
        }
        for (int i = 64; i > 0; i--) {
            g = i;
            bsp_led_ctrl(r, g, b);
            osDelay(20);
        }
        for (int i = 0; i < 64; i++) {
            r = i;
            bsp_led_ctrl(r, g, b);
            osDelay(20);
        }
        for (int i = 64; i > 0; i--) {
            b = i;
            bsp_led_ctrl(r, g, b);
            osDelay(20);
        }
    }
}

