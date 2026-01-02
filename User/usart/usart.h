#ifndef __USART_H__
#define __USART_H__

#include "stm32f4xx.h"
#include <stdio.h>
#include "bsp_lcd.h"
#include <string.h>

#define		USART0_RX_BUFSIZE		2048
#define 	NUM 					10

typedef struct {
	uint16_t start;
	uint16_t len;
	uint16_t curPos;
}USART_RxBufferPtr;

typedef struct {
	uint16_t frame_Start;
	uint16_t frame_Len;
}USART_RxFrame;

typedef struct {
	USART_RxFrame framesBuffer[NUM];
	volatile uint8_t frameWriteIdx;
	volatile uint8_t frameReadIdx;
}USART_FrameQueen;

extern uint8_t USART_RxBuffer[USART0_RX_BUFSIZE];
extern USART_RxBufferPtr usart_rxBufferPtr;
extern USART_RxFrame rx_Frame;
extern USART_FrameQueen rx_frameQueen;

void usart1_Init(uint32_t baudrate);
void damInit(void);
void usart0_PtrInit(void);
void usart_PrintData(USART_RxFrame *usartBuffer);
	
#endif
