// clock and time base
#include "sys.h"
#include "board.h"

uint32_t SystemCoreClock = 4000000UL;   // MSI, 4 MHz after reset. CMSIS wants this name.

static volatile uint32_t s_ms;

// The startup code calls this before main(). Nothing to do, the vector table is already
// at 0x08000000 and main() sets the clock.
void SystemInit(void) { }

void sys_clock_init(void)
{
  // voltage range 1 after reset, 16 MHz needs no wait states there
  RCC->CR |= RCC_CR_HSION;
  while ((RCC->CR & RCC_CR_HSIRDY) == 0U) { }

  FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY) | (0UL << FLASH_ACR_LATENCY_Pos);

  // SYSCLK = HSI16, AHB /1, APB /1
  RCC->CFGR = (RCC->CFGR & ~(RCC_CFGR_SW | RCC_CFGR_HPRE | RCC_CFGR_PPRE)) | RCC_CFGR_SW_0;
  while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_0) { }

  SystemCoreClock = SYSCLK_HZ;

  SysTick->LOAD = (SYSCLK_HZ / 1000UL) - 1UL;
  SysTick->VAL  = 0U;
  NVIC_SetPriority(SysTick_IRQn, 3U);
  SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
}

void SysTick_Handler(void) { s_ms++; }

uint32_t millis(void) { return s_ms; }

void delay_ms(uint32_t ms)
{
  uint32_t t0 = s_ms;
  while ((s_ms - t0) < ms) { }
}

void delay_us(uint32_t us)
{
  // about 4 cycles per loop on a Cortex-M0+ at 16 MHz
  volatile uint32_t n = us * (SYSCLK_HZ / 4000000UL);
  while (n-- != 0U) { }
}
