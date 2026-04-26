/*
 * uart.h
 *
 *  Created on: Jan 24, 2026
 *      Author: Aniket Kaushal
 */

#ifndef INC_UART_H_
#define INC_UART_H_

#include <stdint.h>
#include "stm32f0xx.h"

typedef struct{
	USART_TypeDef *instance;
	uint32_t baudrate;
    uint32_t flags;
    DMA_Channel_TypeDef *channel_transfer;
    DMA_Channel_TypeDef *channel_receive;
}my_uartconfig;

typedef enum {
    UART_OK = 0,
    UART_ERROR,
    UART_BUSY,
    UART_TIMEOUT,
    DMA_CHANNEL_BUSY,
    DMA_CHANNEL_ERROR
} uart_status_t;

void UART_CONFIG(my_uartconfig *init,uint32_t flags);
int UART_TRANSMIT(my_uartconfig *init,char *data);
int UART_DMA_BUSY(my_uartconfig *init);
int UART_RECEIVE_STRING(char *buffer, my_uartconfig *init, int max_length);
int UART_RECEIVE_CHAR(my_uartconfig *init, char *out);
int UART_SEND_CHAR(my_uartconfig *init,char ch);
void DMA_INIT(my_uartconfig *init);
int UART_TRANSFER_DMA(char *data,my_uartconfig *init,int length);
int UART_RECEIVE_DMA(char *data,my_uartconfig *init,int len);


#endif /* INC_UART_H_ */
