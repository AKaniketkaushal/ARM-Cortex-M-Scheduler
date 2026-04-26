#ifndef OS_CORE_H
#define OS_CORE_H

#include <stdint.h>

typedef struct Task_Control_Block
{
    uint32_t *sp;
    uint32_t s_start;
    uint32_t s_end;
    uint8_t state;
    uint32_t x_ticks;
    uint32_t stack_size;
    struct Task_Control_Block *next;
    uint32_t integrity;
} TCB_t;

void os_start_scheduler();
void create_task(void (*task)(void), uint32_t *stack, uint32_t stack_words);
void os_delay(uint32_t ticks);

#endif
