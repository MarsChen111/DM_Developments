//
// Created by 34283 on 2026/11/30.
//
#include "LED_Task.h"
#include <spi_led.h>


void StartLEDTask(void *argument)
{
    /* USER CODE BEGIN StartLEDTask */
    for (;;) {
        bsp_led_RGB();
    }

    /* USER CODE END StartLEDTask */
}

// void StartLEDTask(void *argument)
// {
//     /* USER CODE BEGIN StartUartTask */
//     /* Infinite loop */
//     for(;;)
//     {
//         osDelay(1);
//     }
//     /* USER CODE END StartUartTask */
// }