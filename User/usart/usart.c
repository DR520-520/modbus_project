#include "usart.h"

uint8_t USART_RxBuffer[USART0_RX_BUFSIZE];
USART_RxBufferPtr usart_rxBufferPtr;
USART_RxFrame rx_Frame;
USART_FrameQueen rx_frameQueen;
void usart1_Init(uint32_t baudrate) {
	//GPIO与USART时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);
	//GPIO初始化
	GPIO_InitTypeDef GPIOA_InitStruct;
	GPIOA_InitStruct.GPIO_Pin = GPIO_Pin_9;
	GPIOA_InitStruct.GPIO_Mode = GPIO_Mode_AF;
	GPIOA_InitStruct.GPIO_Speed = GPIO_Fast_Speed;
	GPIOA_InitStruct.GPIO_OType = GPIO_OType_PP;
	GPIOA_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_Init(GPIOA, &GPIOA_InitStruct);
	
	GPIOA_InitStruct.GPIO_Pin = GPIO_Pin_10;
	GPIOA_InitStruct.GPIO_Mode = GPIO_Mode_AF;
	GPIOA_InitStruct.GPIO_Speed = GPIO_Fast_Speed;
	GPIOA_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOA, &GPIOA_InitStruct);
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource9, GPIO_AF_USART1);
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource10, GPIO_AF_USART1);
	
	//USART初始化
	USART_InitTypeDef USART_InitStruct;
	USART_InitStruct.USART_BaudRate = baudrate;
	USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_InitStruct.USART_Parity = USART_Parity_No;
	USART_InitStruct.USART_StopBits = USART_StopBits_1;
	USART_InitStruct.USART_WordLength = USART_WordLength_8b;
	USART_Init(USART1, &USART_InitStruct);
	
	//NVIC配置
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	NVIC_InitTypeDef NVIC_InitStruct;
	NVIC_InitStruct.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStruct.NVIC_IRQChannelSubPriority = 1;
	NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStruct);
	
	//DMA配置
	damInit();
	//USART中断使能
	USART_ITConfig(USART1, USART_IT_IDLE, ENABLE);
	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
	//USART的DMA使能
	USART_DMACmd(USART1, USART_DMAReq_Rx, ENABLE);
	USART_Cmd(USART1, ENABLE);
	
	//初始化结构体
	usart0_PtrInit();
}

void damInit(void) {
	if(DMA_GetCmdStatus(DMA2_Stream5) != ENABLE) {
		DMA_InitTypeDef DMA_InitStruct;
		DMA_InitStruct.DMA_Channel = DMA_Channel_4;
		DMA_InitStruct.DMA_PeripheralBaseAddr = (uint32_t)&(USART1->DR);
		DMA_InitStruct.DMA_Memory0BaseAddr = (uint32_t)USART_RxBuffer;
		DMA_InitStruct.DMA_DIR = DMA_DIR_PeripheralToMemory;
		DMA_InitStruct.DMA_BufferSize = USART0_RX_BUFSIZE;
		DMA_InitStruct.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
		DMA_InitStruct.DMA_MemoryInc = DMA_MemoryInc_Enable;
		DMA_InitStruct.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
		DMA_InitStruct.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
		DMA_InitStruct.DMA_Mode = DMA_Mode_Circular;
		DMA_InitStruct.DMA_Priority = DMA_Priority_High;
		DMA_InitStruct.DMA_FIFOMode = DMA_FIFOMode_Disable;             
		DMA_InitStruct.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;      
		DMA_InitStruct.DMA_MemoryBurst = DMA_MemoryBurst_Single;         
		DMA_InitStruct.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;
		
		DMA_Init(DMA2_Stream5, &DMA_InitStruct);	
		DMA_Cmd(DMA2_Stream5, ENABLE);
	}
}

void usart0_PtrInit(void) {
	usart_rxBufferPtr.start = 0;
	usart_rxBufferPtr.len = 0;
	usart_rxBufferPtr.curPos = 0;
	rx_frameQueen.frameWriteIdx = 0;
	rx_frameQueen.frameReadIdx = 0;
}

void usart_PrintData(void) {
	if(rx_frameQueen.frameReadIdx != rx_frameQueen.frameWriteIdx) {
            uint16_t start = rx_frameQueen.framesBuffer[rx_frameQueen.frameReadIdx].frame_Start;
            uint16_t len = rx_frameQueen.framesBuffer[rx_frameQueen.frameReadIdx].frame_Len;
            
            for(uint16_t i = 0; i < len; i++) {
                uint16_t pos = (start + i) % USART0_RX_BUFSIZE;
                printf("%c", USART_RxBuffer[pos]);
            }
            printf("\n");
            
            rx_frameQueen.frameReadIdx++;
            if(rx_frameQueen.frameReadIdx >= NUM) {
                rx_frameQueen.frameReadIdx = 0;
            }
        }
}

int fputc(int ch, FILE *f)
{
		/* 发送一个字节数据到串口 */
		USART_SendData(USART1, (uint8_t) ch);
		
		/* 等待发送完毕 */
		while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);		
	
		return (ch);
}


int fgetc(FILE *f)
{
		/* 等待串口输入数据 */
		while (USART_GetFlagStatus(USART1, USART_FLAG_RXNE) == RESET);

		return (int)USART_ReceiveData(USART1);
}
