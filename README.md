# ARM-Cortex-M-Scheduler

A custom task scheduler for STM32F072 (ARM Cortex-M0) built to understand the exception-driven context switching internals of the rtos. This project is actively evolving — new scheduling features, synchronization primitives, and hardware support are added incrementally as the underlying concepts are explored and validated.

This project demonstrates how to build a tiny task scheduler on Cortex-M using:

- `SysTick` as the scheduler tick source
- `PendSV` for context switching
- `SVC` to start the first task
- statically allocated task stacks and TCBs
- UART output to observe task execution

# Why this project is built

FreeRTOS and Zephyr are used widely in embedded systems, but their codebases are large enough that following what actually happens at the register level is non-trivial. This project builds a scheduler piece by piece — from raw SysTick and PendSV wiring — to understand exactly what an RTOS kernel does under the hood.

Current state: a working round-robin scheduler with task delay support.

## 🧠 Target Hardware

- **MCU:** STM32F072xB  
- **Core:** ARM Cortex-M0  
- **System Clock:** HSI48 (48 MHz)  
- **Debug UART:** USART2 (PA2/PA3) @ 115200 baud  

---

## 🛠️ Toolchain

- **Compiler:** `arm-none-eabi-gcc`  
- **Build System:** CMake  
- **Code Generation:** STM32CubeMX (for peripheral initialization & project structure)  
- **Debugging:** OpenOCD + ST-Link (via VS Code Cortex-Debug extension)

## What This Project Does

The firmware creates multiple tasks, gives each task its own stack, and switches between them in software.

The current demo:

- configures `USART2` at `115200`
- creates three application threads
- starts the scheduler
- prints thread activity over UART
- uses a simple software mutex demo around UART printing
- supports `os_delay()` for task blocking

## Project Layout

```text
Core/
  Src/
    main.c
    stm32f0xx_it.c
    stm32f0xx_hal_msp.c
    uart.c
  my_os/
    os.c
    os.h
    os_port.c
Drivers/
cmake/
startup_stm32f072xb.s
STM32F072XX_FLASH.ld
```

## Scheduler Architecture

Core scheduler files:

- `Core/my_os/os.c`
- `Core/my_os/os.h`
- `Core/my_os/os_port.c`

Exception flow:

1. `main()` creates tasks and calls `os_start_scheduler()`.
2. `os_start_scheduler()` creates an idle task, sets exception priorities, starts `SysTick`, and triggers `SVC`.
3. `SVC_Handler()` switches thread mode to use `PSP` and starts the first task.
4. `SysTick_Handler()` updates software delay counters and requests a context switch.
5. `PendSV_Handler()` saves the current task context, selects the next runnable task, restores its context, and resumes execution.

## Scheduler Logic

At this current stage the round robin logic is used for switching between the tasks using the circular linked list.

- `create_task()` inserts each task into the task ring.
- `schedule_next()` advances to the next task.
- tasks with `x_ticks > 0` are skipped until their delay expires.
- an idle task is always available so the CPU never has an empty run queue.

This gives a simple round-robin scheduler with delay-based blocking.

## Task Control Block

Each task uses a static `TCB_t`:

```c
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
```

Important properties of the current implementation:

- no dynamic memory allocator is used
- TCBs come from a fixed internal array
- task stacks are provided by the application
- the initial exception frame is built manually in `init_task_stack()`

## Tick Timing

In the current code:

- `SysTick` reload is set to `48000`
- with a `48 MHz` clock, this is about a `1 ms` hardware tick
- the scheduler updates delay counters and pends `PendSV` every `5` SysTicks

So `os_delay(200)` is approximately `1 second` with the current demo timing.

## UART Layer

The ST HAL relies on SysTick internally, which conflicts with the scheduler's tick source. A custom register-level UART driver in Core/Src/uart.c avoids this dependency

Current behavior:

- direct register-level USART configuration
- blocking polling transmit
- simple timeout checks
- optional DMA helper routines are present for future extension

Demo UART settings:

- peripheral: `USART2`
- baud rate: `115200`
- pins: `PA2` TX, `PA3` RX



## Current Demo

The current demo lives in `Core/Src/main.c`.

It creates:

- `thread1()`
- `thread2()`
- `thread3()`

Each thread:

- tries to take a small mutex emulator
- sends a message on UART if it gets the mutex
- releases the mutex
- calls `os_delay(200)`

The demo includes a very small mutex emulator in `main.c`.

It protects the critical section using:

- `__disable_irq()`
- `__enable_irq()`

This is fine for a simple educational demo, but it is not a full RTOS mutex implementation.

The UART output should look similar to:

```text
Thread demo
Thread1 running
Thread2 running
Thread3 running
Thread1 running
Thread2 running
Thread3 running
...
```

## Build

This project uses CMake with STM32CubeMX-generated source structure.

Important build files:

- `CMakeLists.txt`
- `cmake/stm32cubemx/CMakeLists.txt`
- `STM32F072XX_FLASH.ld`
- `startup_stm32f072xb.s`

Typical build commands:

```sh
cmake -S . -B build
cmake --build build
```

Expected output:

```text
build/new_scheduler.elf
```

## Debug

A VS Code Cortex-Debug configuration is included for OpenOCD + ST-Link.

The debug setup expects:

- `OpenOCD`
- `Cortex-Debug`
- an STM32F072 target

If you build the project in WSL and debug from Windows VS Code, the launch configuration already includes a source path substitution:

```json
"preLaunchCommands": [
    "set substitute-path /mnt/c/ C:/"
]
```

## 📚 Key Learnings

- Cortex-M exception model (SVC, PendSV, SysTick)
- Manual stack frame initialization
- PSP vs MSP usage in thread mode
- Cooperative vs preemptive scheduling trade-offs
- Interrupt-safe critical sections

## Limitations

Current limitations of the scheduler:

- fixed maximum task count
- no task priorities
- no dynamic task deletion
- no full mutex/semaphore implementation
- no stack overflow checking yet
- UART printing is blocking and can affect timing
- timing constants are hard-coded in the demo

## Roadmap

Things being actively worked on or planned next:
- [x] Round-robin scheduling
- [x] Task delay support (`os_delay()`)
- [x] Custom UART driver
- [ ] Stack high-watermark monitoring
- [ ] Priority-based scheduling
- [ ] Proper blocking mutex / binary semaphore
- [ ] Configurable tick rate via `os_config.h`
- [ ] Semaphore support
