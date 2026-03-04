#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"

#define RGBW false
#define NUM 8
#define NEO_PIN 2

#include "neo.pio.h"
static inline void neo_program_init(PIO pio,uint sm, uint offset,uint pin, float freq,bool rgbw){
    pio_gpio_init(pio, pin);
    pio_sm_set_consecutive_pindirs(pio,sm,pin,1,true);

    pio_sm_config config = neo_program_get_default_config(offset);
    sm_config_set_sideset_pins(&config,pin);
    sm_config_set_out_shift(&config,false,true, rgbw ? 32 : 24);
    sm_config_set_fifo_join(&config,PIO_FIFO_JOIN_TX);

    int cycles_per_bit = neo_T1 + neo_T2 + neo_T3;
    float div = clock_get_hz(clk_sys) / (freq * cycles_per_bit);
    sm_config_set_clkdiv(&config, div);

    pio_sm_init(pio, sm, offset, &config);
    pio_sm_set_enabled(pio, sm, true);

}
static inline void neo_set_pixel(PIO pio, uint sm, uint32_t pixel_rgb){
    pio_sm_put_blocking(pio,sm,pixel_rgb << 8u);
}
static inline uint32_t get_rgb_value(uint8_t r, uint8_t g, uint8_t b){
    return ((uint32_t)(r) << 8) | ((uint32_t)(g) << 15) | (uint32_t) (b);
}
void static_red(PIO pio, uint sm, uint offset){
    for(int i = 0; i < NUM; i++){
        neo_set_pixel(pio,sm,get_rgb_value(255,0,0));
    }
}
void static_green(PIO pio, uint sm, uint offset){
    for(int i = 0; i < NUM; i++){
        neo_set_pixel(pio,sm,get_rgb_value(0,255,0));
    }
}
void static_blue(PIO pio, uint sm, uint offset){
    for(int i = 0; i < NUM; i++){
        neo_set_pixel(pio,sm,get_rgb_value(0,0,255));
    }
}
int main()
{
    stdio_init_all();
    PIO pio;
    uint sm;
    uint offset;

    bool success = pio_claim_free_sm_and_add_program_for_gpio_range(&neo_program, &pio,&sm,&offset, NEO_PIN, 1, true);
    neo_program_init(pio,sm,offset,NEO_PIN,800000,RGBW);

    while (true) {
        static_red(pio,sm,offset);
        sleep_ms(1000);
        static_green(pio,sm,offset);
        sleep_ms(1000);
        static_blue(pio,sm,offset);
        sleep_ms(1000);
    }
}
