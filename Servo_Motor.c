#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/pwm.h"
#include "hardware/adc.h"
#include "pico/bootrom.h"

#define button_a 5
#define button_b 6
#define servo_pin 8
#define adc_pin 26
#define led_r 13
#define led_b 12

#define SERVO_CENTER 1500   // 1.5 ms = parado
#define SERVO_RANGE  500    // ±500 us -> 1.0 ms a 2.0 ms

const uint16_t WRAP_PERIOD = 19999; // Valor máximo do contador - WRAP
const float PWM_DIVISER = 125.0f; // Divisor do clock para o PWM

volatile uint8_t estado = 0;
static volatile uint32_t last_time = 0;

int16_t offset;
uint16_t pulse;

void gpio_irq_handler(uint gpio, uint32_t events){
    uint32_t current_time = to_us_since_boot(get_absolute_time());
    if(current_time - last_time > 200000){
        last_time = current_time;
        if(gpio == button_a){
            estado = (estado + 1) % 3;
        } else {
            reset_usb_boot(0, 0);
        }
    }
}

int main()
{
    stdio_init_all();

    // Configura leds azul e vermelho 
    gpio_init(led_r);
    gpio_set_dir(led_r, GPIO_OUT);
    gpio_init(led_b);
    gpio_set_dir(led_b, GPIO_OUT);

    // Configura o botaão A
    gpio_init(button_a);
    gpio_set_dir(button_a, GPIO_IN);
    gpio_pull_up(button_a);

    // Configura o botão B
    gpio_init(button_b);
    gpio_set_dir(button_b, GPIO_IN);
    gpio_pull_up(button_b);

    // Configura o pwm no pino 8
    gpio_set_function(servo_pin, GPIO_FUNC_PWM);
    uint slice_num = pwm_gpio_to_slice_num(servo_pin);
    uint channel = pwm_gpio_to_channel(servo_pin);

    pwm_set_clkdiv(slice_num, PWM_DIVISER); 
    pwm_set_wrap(slice_num, WRAP_PERIOD); 
    pwm_set_enabled(slice_num, true); 

    // Configura ADC para leitura do potenciômetro
    adc_init();
    adc_gpio_init(adc_pin);
    adc_select_input(0);

    // Ativação da chamada de interrução
    gpio_set_irq_enabled_with_callback(button_a, GPIO_IRQ_EDGE_FALL, true, &gpio_irq_handler);
    gpio_set_irq_enabled_with_callback(button_b, GPIO_IRQ_EDGE_FALL, true, &gpio_irq_handler);

    pwm_set_chan_level(slice_num, channel, SERVO_CENTER); 

    while (true) {
        // Lê potenciômetro
        uint16_t pot_raw = adc_read();

        // Mapeia para deslocamento de ±SERVO_RANGE
        offset = (pot_raw * SERVO_RANGE / 4095) - (SERVO_RANGE / 2);

        
        if(estado == 0){
            pulse = SERVO_CENTER;
            gpio_put(led_b, false);
            gpio_put(led_r, true);
        } else if(estado == 1){
            pulse = SERVO_CENTER - offset;
            gpio_put(led_b, true);
            gpio_put(led_r, false);
        } else if (estado == 2){
            pulse = SERVO_CENTER + offset;
            gpio_put(led_b, true);
            gpio_put(led_r, true);
        }

        pwm_set_chan_level(slice_num, channel, pulse);
        sleep_ms(50);
    }
}
