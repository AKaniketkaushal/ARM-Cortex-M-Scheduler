#ifndef OS_PORT_H
#define OS_PORT_H

#include <stdint.h>

#define SYST_CSR                *((volatile uint32_t *)0xE000E010)
#define SYST_RVR                *((volatile uint32_t *)0xE000E014)
#define SYST_CVR                *((volatile uint32_t *)0xE000E018)
#define SYST_CALIB              *((volatile uint32_t *)0xE000E01C)
#define ICSR_REG                *((volatile uint32_t *)0xE000ED04)
#define PENDSV_ENA              (1 << 28)
#define SysEnable               (1<<0)
#define SysInterruptEnable      (1<<1)
#define SysClockSrcInt          (1<<2)
#define SysCountFlag            (1<<16)


typedef struct{
    volatile uint32_t CSR;
    volatile uint32_t RVR;
    volatile uint32_t CVR;
    volatile uint32_t CALIB;
}systick_typedef;

#define systick                 ((systick_typedef *)0xE000E010)

void systick_init();


#endif