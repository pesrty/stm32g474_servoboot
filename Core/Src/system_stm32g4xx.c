#include "stm32g4xx.h"

uint32_t SystemCoreClock = 16000000UL;

void SystemInit(void)
{
    /* Enable FPU CP10 & CP11 full access */
    SCB->CPACR |= ((3UL << (10U * 2U)) | (3UL << (11U * 2U)));
    SCB->VTOR = FLASH_BASE;
    __DSB();
    __ISB();
}

void SystemCoreClockUpdate(void)
{
    SystemCoreClock = 170000000UL;
}
