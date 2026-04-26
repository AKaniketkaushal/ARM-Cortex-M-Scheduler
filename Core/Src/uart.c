/*
 * uart.c
 *
 *  Created on: Jan 24, 2026
 *      Author: Aniket Kaushal
 */
#include "uart.h"
#include "main.h"
#include <stdbool.h>

void UART_CONFIG(my_uartconfig *init, uint32_t flags)
{
    if (init->instance == USART1 || init->instance == USART2)
    {
        __HAL_RCC_GPIOA_CLK_ENABLE();

        if (init->instance == USART1)
        {
            __HAL_RCC_USART1_CLK_ENABLE();
            GPIO_InitTypeDef GPIO_InitStruct = {0};
            GPIO_InitStruct.Pin = GPIO_PIN_9 | GPIO_PIN_10; // PA9 (TX), PA10 (RX)
            GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
            GPIO_InitStruct.Pull = GPIO_NOPULL;
            GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
            GPIO_InitStruct.Alternate = GPIO_AF1_USART1;
            HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
        }
        else
        {
            __HAL_RCC_USART2_CLK_ENABLE();
            GPIO_InitTypeDef GPIO_InitStruct = {0};
            GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3; // PA2 (TX), PA3 (RX)
            GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
            GPIO_InitStruct.Pull = GPIO_NOPULL;
            GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
            GPIO_InitStruct.Alternate = GPIO_AF1_USART2;
            HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
        }
    }
    else if (init->instance == USART3)
    {
        __HAL_RCC_GPIOC_CLK_ENABLE();
        __HAL_RCC_USART3_CLK_ENABLE();

        GPIO_InitTypeDef GPIO_InitStruct = {0};
        GPIO_InitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_5;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        GPIO_InitStruct.Alternate = GPIO_AF1_USART3;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
    }
    else if (init->instance == USART4)
    {
        __HAL_RCC_GPIOA_CLK_ENABLE();
        __HAL_RCC_USART4_CLK_ENABLE();

        GPIO_InitTypeDef GPIO_InitStruct = {0};
        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1; // PC10 (TX), PC11 (RX)
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        GPIO_InitStruct.Alternate = GPIO_AF4_USART4; // AF0 for USART4 on PC10/PC11
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    }

    init->instance->CR1 = 0;
    init->instance->CR1 |= init->flags;
    init->instance->CR2 = 0;
    init->instance->CR3 = 0;
    init->instance->BRR = (uint32_t)(48000000 / init->baudrate);
    init->instance->CR1 |= USART_CR1_UE;
    init->instance->CR1 |= USART_CR1_TE;
    init->instance->CR1 |= USART_CR1_RE;
}

void CLEAR_UART_ERROR(my_uartconfig *init)
{
    if (init == NULL || init->instance == NULL)
    {
        return;
    }

    uint32_t status = init->instance->ISR;
    uint32_t clear_mask = 0;

    if (status & USART_ISR_ORE)
    {
        clear_mask |= USART_ICR_ORECF;
    }

    if (status & USART_ISR_FE)
    {
        clear_mask |= USART_ICR_FECF;
    }

    if (status & USART_ISR_NE)
    {
        clear_mask |= USART_ICR_NCF;
    }

    if (status & USART_ISR_PE)
    {
        clear_mask |= USART_ICR_PECF;
    }

    if (status & USART_ISR_CMF)
    {
        clear_mask |= USART_ICR_CMCF;
    }

    if (clear_mask != 0)
    {
        init->instance->ICR = clear_mask;
        uint32_t temp = init->instance->RDR;
        (void)temp;
    }
}

int UART_SEND_CHAR(my_uartconfig *init, char ch)
{
    if (init == NULL || init->instance == NULL)
        return UART_ERROR;
    CLEAR_UART_ERROR(init);
    init->instance->TDR = (uint8_t)(ch);

    // Add timeout protection
    uint32_t timeout = 100000;
    while (!(init->instance->ISR & USART_ISR_TC) && timeout--)
        ;

    if (timeout == 0)
        return UART_TIMEOUT;

    return UART_OK; // FIXED: Added return
}

int UART_TRANSMIT(my_uartconfig *init, char *data)
{
    if (init == NULL || init->instance == NULL || data == NULL)
    {
        return UART_ERROR;
    }

    char *p = data;
    while (*p != '\0')
    {
        CLEAR_UART_ERROR(init);
        uint32_t timeout = 100000;
        while (!(init->instance->ISR & USART_ISR_TXE) && timeout--);

        if (timeout == 0)
            return UART_TIMEOUT;

        init->instance->TDR = (uint8_t)(*p);
        p++;
    }

    uint32_t timeout = 100000;
    while (!(init->instance->ISR & USART_ISR_TC) && timeout--)
        ;

    if (timeout == 0)
        return UART_TIMEOUT;

    return UART_OK;
}

int UART_RECEIVE_CHAR(my_uartconfig *init, char *out)
{
    if (init == NULL || init->instance == NULL || out == NULL)
        return UART_ERROR;

    CLEAR_UART_ERROR(init);

    uint32_t timeout = 100000;
    while (!(init->instance->ISR & USART_ISR_RXNE) && timeout--);

    if (timeout == 0)
        return UART_TIMEOUT;

    *out = (char)(init->instance->RDR);
    return UART_OK;
}

int UART_RECEIVE_STRING(char *buffer, my_uartconfig *init, int max_length)
{
    if (init == NULL || init->instance == NULL || buffer == NULL || max_length <= 0)
        return UART_ERROR;

    int index = 0;
    while (index < (max_length - 1))
    {
        char ch;
        int ret = UART_RECEIVE_CHAR(init, &ch);
        if (ret != UART_OK)
        {
            buffer[index] = '\0';
            return ret; // propagate timeout/error up
        }
        buffer[index++] = ch;
    }

    buffer[index] = '\0';
    return index;
}

DMA_Channel_TypeDef *Get_Receive_Channel(my_uartconfig *init)
{
    if (init == NULL || init->instance == NULL)
    {
        return NULL;
    }

    // --- USART 1 ---
    // Supports Channel 3 (Remap 1) and Channel 5 (Remap 2)
    if (init->instance == USART1)
    {
        if (!(DMA1_Channel3->CCR & DMA_CCR_EN))
        {
            return DMA1_Channel3;
        }
        else if (!(DMA1_Channel5->CCR & DMA_CCR_EN))
        {
            return DMA1_Channel5;
        }
    }

    // --- USART 2 ---
    // Supports Channel 5 (Remap 1) and Channel 6 (Remap 2)
    else if (init->instance == USART2)
    {
        if (!(DMA1_Channel5->CCR & DMA_CCR_EN))
        {
            return DMA1_Channel5;
        }
        else if (!(DMA1_Channel6->CCR & DMA_CCR_EN))
        {
            return DMA1_Channel6;
        }
    }

    // --- USART 3 ---
    // Supports Channel 3 (Remap 2) and Channel 6 (Remap 1)
    else if (init->instance == USART3)
    {
        if (!(DMA1_Channel6->CCR & DMA_CCR_EN))
        {
            return DMA1_Channel6;
        }
        else if (!(DMA1_Channel3->CCR & DMA_CCR_EN))
        {
            return DMA1_Channel3;
        }
    }

    // --- USART 4 ---
    // Supports Channel 6 (Fixed Mapping)
    else if (init->instance == USART4)
    {
        if (!(DMA1_Channel6->CCR & DMA_CCR_EN))
        {
            return DMA1_Channel6;
        }
    }

    return NULL;
}

DMA_Channel_TypeDef *Get_Transfer_Channel(my_uartconfig *init)
{
    if (init == NULL || init->instance == NULL)
    {
        return NULL;
    }

    // --- USART 1 ---
    // Supports Channel 2 (Remap 1) and Channel 4 (Remap 2)
    if (init->instance == USART1)
    {
        if (!(DMA1_Channel2->CCR & DMA_CCR_EN))
        {
            return DMA1_Channel2;
        }
        else if (!(DMA1_Channel4->CCR & DMA_CCR_EN))
        {
            return DMA1_Channel4;
        }
    }

    // --- USART 2 ---
    // Supports Channel 4 (Remap 1) and Channel 7 (Remap 2)
    else if (init->instance == USART2)
    {
        if (!(DMA1_Channel4->CCR & DMA_CCR_EN))
        {
            return DMA1_Channel4;
        }
        else if (!(DMA1_Channel7->CCR & DMA_CCR_EN))
        {
            return DMA1_Channel7;
        }
    }

    // --- USART 3 ---
    // Supports Channel 2 (Remap 2) and Channel 7 (Remap 1)
    else if (init->instance == USART3)
    {
        if (!(DMA1_Channel7->CCR & DMA_CCR_EN))
        {
            return DMA1_Channel7;
        }
        else if (!(DMA1_Channel2->CCR & DMA_CCR_EN))
        {
            return DMA1_Channel2;
        }
    }

    // --- USART 4 ---
    // Supports Channel 7 (Fixed Mapping)
    else if (init->instance == USART4)
    {
        if (!(DMA1_Channel7->CCR & DMA_CCR_EN))
        {
            return DMA1_Channel7;
        }
    }

    // If no channel is available (all busy) or instance is unknown
    return NULL;
}

static void DMA_Safe_Reset(DMA_Channel_TypeDef *channel)
{
    if (channel == NULL)
        return;

    // Disable
    channel->CCR &= ~DMA_CCR_EN;

    // Wait for disable confirmation
    while (channel->CCR & DMA_CCR_EN)
        ;

    // Get channel number for flag clearing
    uint8_t ch_num = 0;
    if (channel == DMA1_Channel1)
        ch_num = 1;
    else if (channel == DMA1_Channel2)
        ch_num = 2;
    else if (channel == DMA1_Channel3)
        ch_num = 3;
    else if (channel == DMA1_Channel4)
        ch_num = 4;
    else if (channel == DMA1_Channel5)
        ch_num = 5;
    else if (channel == DMA1_Channel6)
        ch_num = 6;
    else if (channel == DMA1_Channel7)
        ch_num = 7;

    // Clear all flags
    if (ch_num > 0)
        DMA1->IFCR = (0x0F << ((ch_num - 1) * 4));
}

void DMA_INIT(my_uartconfig *init)
{
    __HAL_RCC_DMA1_CLK_ENABLE();
    init->channel_receive = NULL;
    init->channel_transfer = NULL;
    DMA_Channel_TypeDef *transmit = Get_Transfer_Channel(init);
    DMA_Channel_TypeDef *receive = Get_Receive_Channel(init);
    init->channel_receive = receive;
    init->channel_transfer = transmit;
    init->instance->CR3 |= USART_CR3_DMAR | USART_CR3_DMAT;
}



static void CLEAR_DMA_FLAGS(DMA_Channel_TypeDef *channel)
{
    if (channel == NULL)
        return;

    // Determine channel number
    uint8_t ch_num = 0;
    if (channel == DMA1_Channel1)
        ch_num = 1;
    else if (channel == DMA1_Channel2)
        ch_num = 2;
    else if (channel == DMA1_Channel3)
        ch_num = 3;
    else if (channel == DMA1_Channel4)
        ch_num = 4;
    else if (channel == DMA1_Channel5)
        ch_num = 5;
    else if (channel == DMA1_Channel6)
        ch_num = 6;
    else if (channel == DMA1_Channel7)
        ch_num = 7;
    else
        return;

    // Clear all flags: GIF, TCIF, HTIF, TEIF
    uint32_t clear_mask = (DMA_IFCR_CGIF1 | DMA_IFCR_CTCIF1 |
                           DMA_IFCR_CHTIF1 | DMA_IFCR_CTEIF1)
                          << ((ch_num - 1) * 4);

    DMA1->IFCR = clear_mask;
}

int UART_TRANSFER_DMA(char *data, my_uartconfig *init, int length)
{

    if (init == NULL || init->instance == NULL || length == 0 || data == NULL)
    {
        return UART_ERROR;
    }
    DMA_Channel_TypeDef *channel = init->channel_transfer;
    if (channel == NULL)
    {
        return DMA_CHANNEL_BUSY;
    }

    CLEAR_UART_ERROR(init);
    CLEAR_DMA_FLAGS(init->channel_transfer);
    DMA_Safe_Reset(channel);

    channel->CCR = 0;
    channel->CCR |= DMA_CCR_DIR;
    channel->CPAR = (uint32_t)(&(init->instance->TDR));
    channel->CMAR = (uint32_t)(data);
    channel->CNDTR = length;
    channel->CCR |= DMA_CCR_MINC | DMA_CCR_EN;
    return UART_OK;
}

int UART_DMA_BUSY(my_uartconfig *init)
{
    if (init == NULL || init->instance == NULL)
        return 0;

    DMA_Channel_TypeDef *channel = Get_Transfer_Channel(init);
    if (channel == NULL)
        return 0;

    // Check if DMA is still enabled (busy)
    if (channel->CCR & DMA_CCR_EN)
    {
        // Check if transfer is complete
        if (channel->CNDTR == 0)
        {
            // Transfer done, disable channel
            channel->CCR &= ~DMA_CCR_EN;
            return 0; // Not busy
        }
        return 1; // Still busy
    }

    return 0; // Not busy
}

int UART_RECEIVE_DMA(char *data, my_uartconfig *init, int length)
{

    if (init == NULL || init->instance == NULL || length == 0 || data == NULL)
    {
        return UART_ERROR;
    }
    DMA_Channel_TypeDef *channel = init->channel_receive;
    if (channel == NULL)
    {
        return DMA_CHANNEL_BUSY;
    }

    CLEAR_UART_ERROR(init);
    CLEAR_DMA_FLAGS(init->channel_receive);
    DMA_Safe_Reset(channel);
    channel->CPAR = (uint32_t)(&(init->instance->RDR));
    channel->CMAR = (uint32_t)(data);
    channel->CNDTR = length;
    channel->CCR = DMA_CCR_MINC | DMA_CCR_PL_0;
    channel->CCR |= DMA_CCR_EN;

    return UART_OK;
}

