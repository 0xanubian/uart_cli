#include <stdio.h>

#include "stm32f4xx.h"
#include <adc.h>

char adc_data_str[16] = {0};

void adc_init(void) {
    /* enable clock signal for GPIOA and ADC1 */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    /* set pin1 of GPIOA to analog mode */
    GPIOA->MODER &= ~(GPIO_MODER_MODE1_Msk);
    GPIOA->MODER |= (3u << (GPIO_MODER_MODE1_Pos));
    
    /* 
     * the adc clock max is 36MHZ when supplied 3.3 volts. But my APB2 runs on
     * 84MHZ so I must set the prescalar to 4 so that ADC 84/4 = 21 which is in 
     * range of 36MHZ so it works fine. otherwise the readings woould have been
     * wrong
     */
    ADC->CCR &= ~(3u << (ADC_CCR_ADCPRE_Pos));
    ADC->CCR |= (1u << (ADC_CCR_ADCPRE_Pos));

    /*
     * set sampling time to 84 cycles cause it suits our high impedence trimpot
     * total conversion time = sampling time + 12 cycles.
     */
    ADC1->SMPR2 &= ~(ADC_SMPR2_SMP1_Msk);
    ADC1->SMPR2 |= 4u << ADC_SMPR2_SMP1_Pos;

    /* set sequence length to 1 */
    ADC1->SQR1 &= ~(ADC_SQR1_L_Msk);
    
    /* put channel 1 in first slot of sequnce */
    ADC1->SQR3 = 1u;

    /* turn the adc on */
    ADC1->CR2 |= 1u;

    return;
}

void adc_read(void) {
    /* this is a polling based adc */
    /* start the conversion */
    ADC1->CR2 |= ADC_CR2_SWSTART;

    /* wait for EOC flag */
    while (!(ADC1->SR & ADC_SR_EOC)) {
    }

    /* read the dr register of adc1 */
    uint32_t adc_data = ADC1->DR;

    /* convert the data to float and then to string to print through UART */
    float volt = (adc_data * 3.3f) / 4095.0f;
    snprintf(adc_data_str, sizeof(adc_data_str), "%f volts", volt);
    return;
}
