#include <stdio.h>
#include "os_port.h"
#include "os.h"

extern TCB_t *current;

void systick_init()
{
    systick->CSR |= SysEnable | SysInterruptEnable | SysClockSrcInt;
    systick->RVR = 48000;
    systick->CVR = 0;
}



__attribute__((naked)) void PendSV_Handler(void)
{
    __asm volatile(
        " CPSID i                  \n"
        " MRS r0,PSP               \n"
        " SUB r0,#16               \n"
        " STMIA r0!,{r4,r5,r6,r7}  \n"
        " SUB r0,#32               \n"
        " MOV r4,r8                \n"
        " MOV r5,r9                \n"
        " MOV r6,r10               \n"
        " MOV r7,r11               \n"
        " STMIA r0!,{r4,r5,r6,r7}  \n"
        " SUB r0,#16               \n"
        " LDR r1,=current          \n"
        " LDR r1,[r1]              \n"
        " STR r0,[r1]              \n"
        " PUSH {lr}                \n"
        " bl  schedule_next        \n"
        " LDR r0,=current          \n"
        " LDR r0,[r0]              \n"
        " LDR r0,[r0]              \n"
        " LDMIA r0!,{r4-r7}        \n"
        " MOV r8,r4                \n"
        " MOV r9,r5                \n"
        " MOV r10,r6               \n"
        " MOV r11,r7               \n"
        " LDMIA r0!,{r4-r7}        \n"
        " MSR psp,r0               \n"
        " POP {r0}                 \n"
        " MOV lr, r0               \n"
        " CPSIE i                  \n"
        " BX lr                    \n"
    );
}

__attribute__((naked)) void SVC_Handler(void)
{
  __asm volatile(
    "LDR r0,=current       \n"
    "LDR r0,[r0]           \n"
    "LDR r0,[r0]           \n"
    "ADD r0, #32           \n"
    "MSR psp,r0            \n"
    "MOVS r1,#2            \n"
    "MSR CONTROL,r1        \n"
    "ISB                   \n"
    "LDR r0, =0xFFFFFFFD   \n"
    "MOV lr,r0             \n"
    "BX  lr                \n"
);
}
