#ifndef __UART_CONTROL_H
#define __UART_CONTROL_H

#include <stdint.h>
#include <stm32f10x.h>

#define UART_BAUD 9600U

void UART1_Init(void){
    SystemCoreClockUpdate();
    uint32_t pclk2 = SystemCoreClock;
    // uint32_t prescaler = (RCC->CFGR & RCC_CFGR_PPRE2) >> 11;
    // if (prescaler >= 4U) {
    //     pclk2 >>= prescaler - 3U;
    // }

    // включаем тактирование USART1, GPIOA, альтернативных функций
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN | RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN;

    // настраиваем PA9 TX
    GPIOA->CRH &= ~(GPIO_CRH_MODE9 | GPIO_CRH_CNF9);
    // Ставим MODE9: 01 (выход макс 10 МГц); CNF9: 10 (alternate function push pull)
    GPIOA->CRH |= GPIO_CRH_MODE9_0 | GPIO_CRH_CNF9_1;

    // настраиваем PA10 RX
    GPIOA->CRH &= ~(GPIO_CRH_MODE10 | GPIO_CRH_CNF10);
    // Ставим MODE10: 00 (вход); CNF9: 10 (вход с подтягивающим резистором)
    GPIOA->CRH |= ~(GPIO_CRH_MODE10) | GPIO_CRH_CNF9_1;
    GPIOA->ODR |= GPIO_ODR_ODR9;

    USART1->BRR = (pclk2 + UART_BAUD / 2U) / UART_BAUD; //скорость 9600 бод => передача одного байта за 1042 мкс.

    // включаем приёмник, передатчик и сам usart соответственно
    USART1->CR1 |= USART_CR1_RE | USART_CR1_TE | USART_CR1_UE;
    USART1->CR2 = 0;
    USART2->CR3 = 0;
}

void UART1_Write(uint8_t data)
{
    while ((USART1->SR & USART_SR_TXE) == 0);
    
    USART1->DR = data;
}

uint8_t UART1_Read(void) 
{
    while((USART1->SR & USART_SR_RXNE) == 0){
        // фикс для пиксимлаба, чтобы он мог считывать несколько символов за раз.
        (void)GPIOA->IDR;

    }

    return USART1->DR;
}
#endif