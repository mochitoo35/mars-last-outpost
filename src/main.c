#include "stm32l4xx_hal.h"
#include "serial.h"
#include "game.h"

int main(void)
{
    // Set up the HAL tick before using UART timeouts.
    HAL_Init();

    if (serial_init())
    {
        game_run();
    }

    // Idle here after Quit or if UART setup fails.
    for (;;)
    {
    }
}
