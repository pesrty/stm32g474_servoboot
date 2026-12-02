#ifndef __CORE_CM4_H_GENERIC
#define __CORE_CM4_H_GENERIC

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define __I   volatile const
#define __O   volatile
#define __IO  volatile

#ifndef __STATIC_INLINE
#define __STATIC_INLINE static inline
#endif

#ifndef __NO_RETURN
#define __NO_RETURN __attribute__((__noreturn__))
#endif

typedef struct {
    __I  uint32_t CPUID;
    __IO uint32_t ICSR;
    __IO uint32_t VTOR;
    __IO uint32_t AIRCR;
    __IO uint32_t SCR;
    __IO uint32_t CCR;
    __IO uint8_t  SHP[12U];
    __IO uint32_t SHCSR;
    __IO uint32_t CFSR;
    __IO uint32_t HFSR;
    __IO uint32_t DFSR;
    __IO uint32_t MMFAR;
    __IO uint32_t BFAR;
    __IO uint32_t AFSR;
    __I  uint32_t PFR[2U];
    __I  uint32_t DFR;
    __I  uint32_t ADR;
    __I  uint32_t MMFR[4U];
    __I  uint32_t ISAR[5U];
         uint32_t RESERVED0[5U];
    __IO uint32_t CPACR;
} SCB_Type;

typedef struct {
    __IO uint32_t CTRL;
    __IO uint32_t LOAD;
    __IO uint32_t VAL;
    __I  uint32_t CALIB;
} SysTick_Type;

typedef struct {
    __IO uint32_t ISER[8U];
         uint32_t RESERVED0[24U];
    __IO uint32_t ICER[8U];
         uint32_t RESERVED1[24U];
    __IO uint32_t ISPR[8U];
         uint32_t RESERVED2[24U];
    __IO uint32_t ICPR[8U];
         uint32_t RESERVED3[24U];
    __IO uint32_t IABR[8U];
         uint32_t RESERVED4[56U];
    __IO uint8_t  IP[240U];
         uint32_t RESERVED5[644U];
    __O  uint32_t STIR;
} NVIC_Type;

#define SCS_BASE        (0xE000E000UL)
#define SysTick_BASE    (SCS_BASE + 0x0010UL)
#define NVIC_BASE       (SCS_BASE + 0x0100UL)
#define SCB_BASE        (SCS_BASE + 0x0D00UL)

#define SCB             ((SCB_Type *)SCB_BASE)
#define SysTick         ((SysTick_Type *)SysTick_BASE)
#define NVIC            ((NVIC_Type *)NVIC_BASE)

#define SCB_AIRCR_VECTKEY_Pos       16U
#define SCB_AIRCR_PRIGROUP_Msk      (7UL << 8U)
#define SCB_AIRCR_SYSRESETREQ_Msk   (1UL << 2U)
#define SysTick_CTRL_CLKSOURCE_Msk  (1UL << 2U)
#define SysTick_CTRL_ENABLE_Msk     (1UL << 0U)

#if defined(__arm__) || defined(__thumb__)
__STATIC_INLINE void __NOP(void)         { __asm volatile ("nop"); }
__STATIC_INLINE void __DSB(void)         { __asm volatile ("dsb 0xF":::"memory"); }
__STATIC_INLINE void __ISB(void)         { __asm volatile ("isb 0xF":::"memory"); }
__STATIC_INLINE void __disable_irq(void) { __asm volatile ("cpsid i" : : : "memory"); }
__STATIC_INLINE void __enable_irq(void)  { __asm volatile ("cpsie i" : : : "memory"); }
__STATIC_INLINE void __set_MSP(uint32_t topOfMainStack)
{
    __asm volatile ("MSR msp, %0" : : "r" (topOfMainStack) : );
}
__STATIC_INLINE void __set_CONTROL(uint32_t control)
{
    __asm volatile ("MSR control, %0" : : "r" (control) : "memory");
    __ISB();
}
#else
/* Host syntax-check fallback */
__STATIC_INLINE void __NOP(void) {}
__STATIC_INLINE void __DSB(void) {}
__STATIC_INLINE void __ISB(void) {}
__STATIC_INLINE void __disable_irq(void) {}
__STATIC_INLINE void __enable_irq(void) {}
__STATIC_INLINE void __set_MSP(uint32_t topOfMainStack) { (void)topOfMainStack; }
__STATIC_INLINE void __set_CONTROL(uint32_t control) { (void)control; }
#endif

__NO_RETURN __STATIC_INLINE void NVIC_SystemReset(void)
{
    __DSB();
    SCB->AIRCR = (uint32_t)((0x5FAUL << SCB_AIRCR_VECTKEY_Pos) |
                            (SCB->AIRCR & SCB_AIRCR_PRIGROUP_Msk) |
                            SCB_AIRCR_SYSRESETREQ_Msk);
    __DSB();
    for (;;) {
        __NOP();
    }
}

#ifdef __cplusplus
}
#endif

#endif /* __CORE_CM4_H_GENERIC */
