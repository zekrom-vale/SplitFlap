// ShiftRegister.h
#ifndef SHIFT_REGISTER_H
#define SHIFT_REGISTER_H

#include <math.h>
#include <vector>
#include <cstdint>
#include <cstdlib>
#include <type_traits>
#include <sys/types.h>
#include "stdlib.h"
#include "hardware/pio.h"
#include "shift_register.pio.h"
#include <hardware/clocks.h>
#include <hardware/gpio.h>
#include <hardware/structs/clocks.h>


void init_pio_hardware(PIO pio, uint sm, uint offset, int PIN_DATA, int PIN_CLK, int size){
    // 1. Load the default config for our program
    pio_sm_config c = shift_register_program_get_default_config(offset);

    // 2. Map the Data pin (OUT) and Clock pin (Sideset)
    sm_config_set_out_pins(&c, PIN_DATA, 1);
    sm_config_set_sideset_pins(&c, PIN_CLK);

    // 3. Set the pin directions in the PIO
    pio_gpio_init(pio, PIN_DATA);
    pio_gpio_init(pio, PIN_CLK);
    pio_sm_set_consecutive_pindirs(pio, sm, PIN_DATA, 1, true);
    pio_sm_set_consecutive_pindirs(pio, sm, PIN_CLK, 1, true);

    // 4. Configure the Shift Register (OSR)
    // Shift right = false (MSB first), Autopull = false, Threshold = 32
    sm_config_set_out_shift(&c, false, false, 32);

    // 5. Set the clock speed (optional but recommended)
    // System clock is usually 125MHz. Let's aim for 10MHz.
    float div = (float)clock_get_hz(clk_sys) / ( 10 * 1000000);
    sm_config_set_clkdiv(&c, div);

    // 6. Initialize and start the State Machine
    pio_sm_init(pio, sm, offset, &c);
    pio_sm_set_enabled(pio, sm, true);

    pio_sm_exec(pio, sm, pio_encode_set(pio_y, size - 1));
}

/**
 * Abstracts the data of a shift register to a vector of uint32_t
 * Using types other than uint*_t will break things
 * uint32_t is recomeneded due to the pio using 32 bits
 */
template<typename T = uint32_t>
class ShiftRegister{
private:
    const int data_pin, clock_pin, latch_pin, oe_pin;
    // Coil state for all 12 motors (12 motors * 4 coils = 48 bits)
    PIO pio;
    uint sm;
    const uint8_t size;
    const uint16_t length;

    std::vector<T> coil_state;

public:
    /*
     * Creates a new ShiftRegister Abstraction
     * data   : Data pin
     * clock  : Clock pin
     * latch  : Latch pin
     * oe     : Output enable pin recomended but not required to be a real pin
     * lehgth_: Amount of values to store rounded up to the nearest T multiple
     * size_  : Allocation of data size
     */
    ShiftRegister(const int data, const int clock, const int latch, const int oe, uint16_t length_, uint8_t size_ = 4) :
    data_pin(data),
    clock_pin(clock),
    latch_pin(latch),
    oe_pin(oe),
    size(size_),
    length(std::ceil(length_*size_/(float)sizeof(T))), //(7+1)*2/8 = 2
    coil_state(length, 0){
        init();
    }

    void init(){
        //Setup pins
        gpio_init(data_pin);
        gpio_init(clock_pin);
        gpio_init(latch_pin);
        gpio_init(oe_pin);
        gpio_set_dir(data_pin, GPIO_OUT);
        gpio_set_dir(clock_pin, GPIO_OUT);
        gpio_set_dir(latch_pin, GPIO_OUT);
        gpio_set_dir(oe_pin, GPIO_OUT);
        output(false);

        // Choose which PIO hardware to use (0 or 1)
        pio = pio0;
        // 1. Find a free state machine on this PIO
        sm = pio_claim_unused_sm(pio, true);

        // 2. Load the program into the PIO's shared instruction memory
        uint offset = pio_add_program(pio, &shift_register_program);

        // 3. Initialize our specific hardware config
        init_pio_hardware(pio, sm, offset, data_pin, clock_pin, length);

        updateOutputs(); // Ensure all outputs are low
    }

    void setCoilByte(int global_byte_index, T state){
        coil_state[global_byte_index] = state;
    }

    /*
     * Set the coil bits at the given index
     */
    void setCoil(int index, T state, bool safe=true){
        //0b00112233
        //For index 7 last 2 bits of 2ed byte
        const int x =  sizeof(T)/size; // uint8_t : 8/2 = 4
        int bitIndex = (index % x) * size; // 7: 7%4*2 -> 3*2 -> 6
        int arrayIndex = std::floor(index / (float)x); // 7: floor(7/4) = 1

        const T clear =
            ~(
                (2^size-1) //0b11
                << bitIndex //0b1100 : bitIndex=1
            );
            //Now 0b...11110011
        //Prevent corruption
        if(safe)state = state & (2^size-1);
        //Shift it
        state = state << bitIndex;
        coil_state[arrayIndex] = coil_state[arrayIndex] & clear | state;
    }

    // The only function that physically writes data to the 74HC595 chain
    void updateOutputs() const{
        gpio_put(latch_pin, 0);
        if constexpr (std::is_same_v<T, uint32_t>){
            for (T word: coil_state) {
                pio_sm_put_blocking(pio, sm, word);
            }
        }
        else if constexpr (std::is_same_v<T, uint64_t>){
            for (uint64_t word64: coil_state) {
                pio_sm_put_blocking(pio, sm, (uint32_t)word64);
                pio_sm_put_blocking(pio, sm, (uint32_t)word64>>sizeof(uint32_t));
            }
        }
        else {
            for(int i=0; i<length; i+=sizeof(T)){
                uint32_t word = coil_state[i];
                for(int j; j<sizeof(uint32_t)/sizeof(T) && i+j<length*size; j++){
                    word = word<<sizeof(T);
                    word |= coil_state[i+j];
                }
                pio_sm_put_blocking(pio, sm, word);
            }
        }

        gpio_put(latch_pin, 1);
        // 2. Push the data in 32-bit chunks
        // Logic: [Byte 0][Byte 1][Byte 2][Byte 3]
        //        [00001111][22223333][44445555][66667777]
        /*for(int i=0; i<length; i+=4){
            uint32_t word = coil_state[i];
            //[00001111]
            word <<=8;
            if(i+1<length){
                word |= coil_state[i+1];
            }
            //[00001111][22223333]
            word <<=8;
            if(i+2<length){
                word |= coil_state[i+2];
            }
            //[00001111][22223333][44445555]
            word <<=8;
            if(i+3<length){
                word |= coil_state[i+3];
            }
            //[00001111][22223333][44445555][66667777]
            pio_sm_put_blocking(pio, sm, word);
        }*/
    }

    /*
     * Turns on or off the output
     */
    void output(bool state) const{
        //Turn on
        if(state)gpio_put(oe_pin, 1);
        //Turn off
        else gpio_put(oe_pin, 0);
    }
};
#endif
