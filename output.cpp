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
    Output(){};

    //Sends the data to the pins or elseware depending on the derived class
    virtual void send(uint8_t data)const{};
    //Updates the data if the derived class needs to
    virtual void update(uint32_t tick = 0)const{};
    //Disables outputs
    virtual void disable(uint32_t tick = 0)const{}
    //Enables output
    virtual void enable(uint32_t tick = 0)const{}
    //Sets the output index
    virtual void setIndex(int i){};

    virtual std::unique_ptr<Output> clone();
};


/*
 * Abstracts the simple direct output of pins
 */
class OutputPin: public Output{
private:
    std::vector<int> pins;
public:
    OutputPin(std::vector<int> pins_) : pins(pins_){
        for(int i=0; i<pins_.size(); i++){
            gpio_init(pins[i]);
            gpio_set_dir(pins[i], GPIO_OUT);
        }

    };
    void send(uint8_t data) const{
        for(int i=0; i<pins.size(); i++){
            gpio_put(pins[i], data & 1);
            data = data>>1;
        }
    };

    std::unique_ptr<Output> clone(){
        return std::make_unique<OutputPin>(pins);
    };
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
    OutputShiftRegister(int i, std::shared_ptr<ShiftRegister<T>> reg, std::shared_ptr<Hardware> hw):index(i), sr(reg), hardware(hw){
    };
    void send(uint8_t state) const{
        sr->setCoil(index, state);
    };
    void update(uint32_t tick = 0) const{
        // PREVENT DOUBLE TRIGGER:
        if (hardware->last_tick == tick) return;
        // Mark as updated for this cycle
        hardware->last_tick = tick;
        sr->updateOutputs();
    }
    void disable(uint32_t tick = 0) const{
        // PREVENT DOUBLE TRIGGER:
        if (hardware->last_tick == tick) return;
        // Mark as updated for this cycle
        hardware->last_tick = tick;
        sr->output(false);
    }
    void enable(uint32_t tick = 0) const{
        // PREVENT DOUBLE TRIGGER:
        if (hardware->last_tick == tick) return;
        // Mark as updated for this cycle
        hardware->last_tick = tick;
        sr->output(true);
    }

    //Sets the input index
    void setIndex(int i){
        index = i;
    };

    std::unique_ptr<Output> clone(){
        return std::make_unique<OutputShiftRegister>(index, sr, hardware);
    }
};
#endif


#ifndef INPUT_H
#define INPUT_H

#include "stdlib.h"
#include <cstdlib>
#include <sys/types.h>
#include "ShiftRegister.cpp"

/*
 * Abstracts the output of data with any type of output direct or indirect
 * This class does nothing on it's own use the extentions instead
 */
class Input{
public:
    Input(){};

    //Reads the data on the pin or elseware depending on the derived class
    virtual bool read()const{
        return false;
    };
    //Updates the data if the derived class needs to
    virtual void update()const{};

    //Sets the input index
    virtual void setIndex(int i){};

    virtual std::unique_ptr<Input> clone();
};

/*
 * Abstracts the simple direct output of pins
 */
class InputPin: public Input{
private:
    const int pin;
public:
    InputPin(int p): pin(p){
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_IN);
    };
    const bool read(){
        return gpio_get(pin);
    };

    std::unique_ptr<Input> clone(){
        return std::make_unique<InputPin>(pin);
    }
};

template<typename T>
class Mux{
private:
    const int read_pin;
    std::vector<int> select_pins;
public:
    Mux(const int r, const std::vector<int> sel):read_pin(r), select_pins(sel){
        gpio_init(read_pin);
        gpio_set_dir(read_pin, GPIO_IN);
        for(int i=0; i<select_pins.size(); i++){
            gpio_init(select_pins[i]);
            gpio_set_dir(select_pins[i], GPIO_OUT);
        }
    }

    bool read(T sel) const{
        for(int i=0; i<select_pins.size(); i++){
            gpio_put(select_pins[i], sel & 1);
            sel=sel>>1;
        }
        return gpio_get(read_pin);
    }
};

template<typename T>
class InputMux:public Input{
private:
    std::shared_ptr<Mux<T>> mux;
    int index;
public:
    //Sets the input pin
    void setIndex(int i){
        index = i;
    };
    InputMux(std::shared_ptr<Mux<T>> m, int i):index(i), mux(m){
    }

    bool read() const{
        return mux->read(index);
    }

    std::unique_ptr<Input> clone(){
        return std::make_unique<InputMux<T>>(mux, index);
    }
};

#endif
