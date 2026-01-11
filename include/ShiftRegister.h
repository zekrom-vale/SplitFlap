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
    ShiftRegister(const int data, const int clock, const int latch, const int oe, uint16_t length_, uint8_t size_ = 4);

    void init();
    void setCoilByte(int global_byte_index, T state);
    void setCoil(int index, T state, bool safe=true);
    void updateOutputs() const;
    void output(bool state) const;
};

#endif