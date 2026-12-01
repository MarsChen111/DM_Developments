//
// Created by 34283 on 2026/11/16.
//

#ifndef DM_DEV_SPI_LED_H
#define DM_DEV_SPI_LED_H
#include <stdint.h>

void bsp_led_init();
void bsp_led_test();
void bsp_led_ctrl(uint8_t R, uint8_t G, uint8_t B);
void bsp_led_RGB();

#endif //DM_DEV_SPI_LED_H
