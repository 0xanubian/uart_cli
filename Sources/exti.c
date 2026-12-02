#include <stdlib.h>

#include "stm32f4xx.h"
#include "exti.h"
#include "uart.h"

volatile uint32_t btn_pressed_counter = 0u;
char buf[16] = {0};

void exti_init() {
    /* enable clock for GPIOB and SYSCFG */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;

    /* set GPIOB pin 0 to input mode */
    GPIOB->MODER &= ~GPIO_MODER_MODE0_Msk;
    
    /* set the port to pull up so by default it reads high voltage */
    GPIOB->PUPDR &= ~GPIO_PUPDR_PUPD0_Msk;
    GPIOB->PUPDR |= GPIO_PUPDR_PUPD0_0;

    /* map port B to EXTI line 0 */
    SYSCFG->EXTICR[0] &= ~SYSCFG_EXTICR1_EXTI0;
    SYSCFG->EXTICR[0] |= SYSCFG_EXTICR1_EXTI0_PB;

    /* enable falling trigger and disable rising trigger */
    EXTI->FTSR |= EXTI_FTSR_TR0;
    EXTI->RTSR &= ~EXTI_RTSR_TR0_Msk;

    /* clear the pending */
    EXTI->PR = EXTI_PR_PR0;

    /* unmask the EXTI line 0 */
    EXTI->IMR |= EXTI_IMR_IM0;

    /* set the priority for the interrupt */
    NVIC_SetPriority(EXTI0_IRQn, 4);
    NVIC_EnableIRQ(EXTI0_IRQn);
}

void EXTI0_IRQHandler() {
    if (EXTI->PR & EXTI_PR_PR0) {
        /* clear the pending bit */
        EXTI->PR = EXTI_PR_PR0;

        /* mask the exti line 0 to stop accepting any interrupt */
        EXTI->IMR &= ~(EXTI_IMR_IM0);

        /* start the timer */
        TIM2->CR1 |= TIM_CR1_CEN;
    }
}

void timer_init() {
    /* enable the clock signal for TIM2 */
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    /* 
     * set prescalar and auto reload register to get 0.1 ms resolution and 
     * 200 ticks 
     */
    TIM2->PSC = 8399u;
    TIM2->ARR = 199u;

    /* enable OPM */
    TIM2->CR1 |= TIM_CR1_OPM;

    /* enable UIE bit : it enables update interrupt */
    TIM2->DIER |= TIM_DIER_UIE;

    /* set the update generation bit in EGR to reset the counter */
    TIM2->EGR |= TIM_EGR_UG;

    /* clear UIF otherwise firmware will fire an interrupt after boot */
    TIM2->SR &= ~(TIM_SR_UIF_Msk);

    /* 
     * there was a bug that the timer handler was firng at the boot time 
     * to fix i cleared the pending bit at the initialising time
     */
    NVIC_ClearPendingIRQ(TIM2_IRQn);

    /* set priority and enable interrupt */
    NVIC_SetPriority(TIM2_IRQn, 3);
    NVIC_EnableIRQ(TIM2_IRQn);
}

void TIM2_IRQHandler() {
    /* clear UIF to prevent repeated hanlder fire */
    TIM2->SR &= ~(TIM_SR_UIF_Msk);

    /* is the pin still low then increment the counter */
    if ((GPIOB->IDR & GPIO_IDR_ID0_Msk) == 0) btn_pressed_counter++;

    /* clear pending bit of exti line */
    EXTI->PR = EXTI_PR_PR0;

    /* unmask the exti line */
    EXTI->IMR |= EXTI_IMR_IM0;

    utoa(btn_pressed_counter, buf, 10);
    uart_puts("EXTI button pressed... button pressed counter: ");
    uart_puts(buf);
    uart_puts("\r\n-> ");
}
