#include "os.h"
#include "os_port.h"
#include <stdio.h>
#include "main.h"

#define MAX_TASKS 20
TCB_t *current = NULL;
static TCB_t heap[MAX_TASKS] = {0};
static TCB_t *head = NULL;
static uint32_t num_tasks_created = 0;
static uint8_t heap_occupied[MAX_TASKS] = {0};
#define XPSR_THUMB (1 << 24)
static int scheduer_running = 0;
static int x_ticks = 0;
#define IDLE_THRED_SIZE 64U

static uint32_t stack4[IDLE_THRED_SIZE];

void idle_thread()
{
  while(1)
  {

  }
}

void SysTick_Handler(void)
{
    HAL_IncTick();
    x_ticks++;
    if (x_ticks == 5)
    {
        x_ticks = 0;
        if (scheduer_running)
        {
            TCB_t *temp = current;
            if(temp->x_ticks>0)
            {
                temp->x_ticks--;
            }
            temp=temp->next;

            while (temp != current)
            {
                if (temp->x_ticks > 0)
                {
                    temp->x_ticks--;
                }
                temp = temp->next;
            }
            ICSR_REG |= PENDSV_ENA;
        }
    }
}

TCB_t *allocate_memory()
{
    if (num_tasks_created >= MAX_TASKS)
    {
        return NULL;
    }
    for (int i = 0; i < MAX_TASKS; i++)
    {
        if (heap_occupied[i] == 0)
        {
            heap_occupied[i] = 1;
            return (&heap[i]);
        }
    }
    return NULL;
}

void os_delay(uint32_t ticks)
{
    __disable_irq();
    current->x_ticks = ticks;
    __enable_irq();
    ICSR_REG |= PENDSV_ENA;
}

void init_task_stack(uint32_t *stack, TCB_t *new_task, void (*task)(void))
{
    uint32_t *sp = stack;

    *(--sp) = XPSR_THUMB;
    *(--sp) = (uint32_t)task;
    *(--sp) = 0xFFFFFFFD;
    *(--sp) = 0;
    *(--sp) = 0;
    *(--sp) = 0;
    *(--sp) = 0;
    *(--sp) = 0;
    for (int i = 0; i < 8; i++)
    {
        *(--sp) = 0;
    }
    new_task->sp = sp;
}

void create_task(void (*task)(void), uint32_t *stack, uint32_t stack_words)
{
    TCB_t *new_task = allocate_memory();
    if (!new_task)
        return;

    uintptr_t stack_top = ((uintptr_t)&stack[stack_words]) & ~((uintptr_t)0x7);
    uint32_t *stackTop = (uint32_t *)stack_top;

    uint32_t *stackBottom = &stack[0];

    new_task->s_start = (uint32_t)stackBottom;
    new_task->s_end = (uint32_t)stackTop;
    new_task->stack_size = stack_words;
    new_task->x_ticks=0;

    init_task_stack(stackTop, new_task, task);

    if (head == NULL)
    {
        current = new_task;
        head = new_task;
        current->next = head;
    }
    else
    {
        TCB_t *temp = head;
        while (temp->next != head)
            temp = temp->next;
        temp->next = new_task;
        new_task->next = head;
    }
    num_tasks_created++;
}
void schedule_next()
{
     do {
        current = current->next;
    } while (current->x_ticks > 0);
}

void os_start_scheduler()
{
    if (current == NULL)
    {
        return;
    }
    create_task(idle_thread, stack4, IDLE_THRED_SIZE);

    *(uint32_t *)0xE000ED1C |= (0x40 << 24); // SVC priority
    *(uint32_t *)0xE000ED20 |= (0xFF << 16); // PendSV priority
    systick_init();
    scheduer_running = 1;
    __asm volatile("SVC #0");
}
