#include <stdint.h>

extern volatile uint32_t adc_data;
extern char adc_data_str[16];

void adc_init();
void adc_read();
