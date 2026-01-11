#ifndef OUTPUT_H
#define OUTPUT_H
#include "stdlib.h"
#include "hardware/gpio.h"
#include <cstdint>
#include <cstdlib>
#include <sys/types.h>
#include "ShiftRegister.cpp"
#include <cstdio>
#include <vector>
#include <memory>
#include "stdlib.h"
#include <cstdlib>
#include <sys/types.h>
#include "ShiftRegister.cpp"

// This represents the actual hardware resource (e.g., a Stepper Driver)
struct Hardware {
    uint32_t last_tick = UINT32_MAX; // Initialize to max to avoid tick 0 collision
    uint pin_step;
    uint pin_dir;
};

/*
 * Abstracts the output of data with any type of output direct or indirect
 * This class does nothing on it's own use the extentions instead
 */
class Output{
    public:
    Output();

    //Sends the data to the pins or elseware depending on the derived class
    virtual void send(uint8_t data)const;
    //Updates the data if the derived class needs to
    virtual void update(uint32_t tick = 0)const;
    //Disables outputs
    virtual void disable(uint32_t tick = 0)const;
    //Enables output
    virtual void enable(uint32_t tick = 0)const;
    //Sets the output index
    virtual void setIndex(int i);

    virtual std::unique_ptr<Output> clone();
};

/*
 * Abstracts the simple direct output of pins
 */
class OutputPin: public Output{
private:
    std::vector<int> pins;
public:
    OutputPin(std::vector<int> pins_);
    void send(uint8_t data) const;
    std::unique_ptr<Output> clone();
};

/*
 * Abstracts the shift register output
 */
template <typename T = uint32_t>
class OutputShiftRegister: public Output{
private:
    std::shared_ptr<ShiftRegister<T>> sr;
    int index;
    std::shared_ptr<Hardware> hardware;
public:
    OutputShiftRegister(int i, std::shared_ptr<ShiftRegister<T>> reg, std::shared_ptr<Hardware> hw);
    void send(uint8_t state) const;
    void update(uint32_t tick) const;
    void disable(uint32_t tick) const;
    void enable(uint32_t tick) const;

    //Sets the input index
    void setIndex(int i);

    std::unique_ptr<Output> clone();
};

#endif