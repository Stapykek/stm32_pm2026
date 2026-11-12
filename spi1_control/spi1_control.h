#ifndef __SPI1_CONTROL_H
#define __SPI1_CONTROL_H

#include <stdint.h>
#include <stm32f10x.h>

void SPI1_Init(void){
	// Тактирование SPI
	RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;

	// Настройка SPI
	SPI1->CR1 |= SPI_CR1_CPOL | SPI_CR1_CPHA |
				SPI_CR1_MSTR | SPI_CR1_BR_2 |
				SPI_CR1_SSM;
	
	SPI1->CR1 |= SPI_CR1_SPE;
}

void SPI1_Write(uint8_t data)
{
	// Ожидание освобождения буфера передачи
	while(!(SPI1->SR & SPI_SR_TXE));
	
	SPI1->DR = data;
}

uint8_t SPI1_Read(void) {
	SPI1->DR = 0;

	while (!(SPI1->SR & SPI_SR_RXNE));

	return SPI1->DR;
}


#endif