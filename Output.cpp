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
#include "Output.h"

Output::Output(){};
void Output::send(uint8_t data)const{};
void Output::update(uint32_t tick)const{};
void Output::disable(uint32_t tick)const{};
void Output::enable(uint32_t tick)const{};
void Output::setIndex(int i){};

std::unique_ptr<Output> Output::clone(){
    return std::make_unique<Output>();
}


OutputPin::OutputPin(std::vector<int> pins_) : pins(pins_){
    for(int i=0; i<pins_.size(); i++){
        gpio_init(pins[i]);
        gpio_set_dir(pins[i], GPIO_OUT);
    }

};

void OutputPin::send(uint8_t data) const{
    for(int i=0; i<pins.size(); i++){
        gpio_put(pins[i], data & 1);
        data = data>>1;
    }
};

std::unique_ptr<Output> OutputPin::clone(){
    return std::make_unique<OutputPin>(pins);
};

template <typename T>
OutputShiftRegister<T>::OutputShiftRegister(int i, std::shared_ptr<ShiftRegister<T>> reg, std::shared_ptr<Hardware> hw):index(i), sr(reg), hardware(hw){}
template <typename T>
void OutputShiftRegister<T>::send(uint8_t state) const{
    sr->setCoil(index, state);
};
template <typename T>
void OutputShiftRegister<T>::update(uint32_t tick) const{
    // PREVENT DOUBLE TRIGGER:
    if (hardware->last_tick == tick) return;
    // Mark as updated for this cycle
    hardware->last_tick = tick;
    sr->updateOutputs();
};
template <typename T>
void OutputShiftRegister<T>::disable(uint32_t tick) const{
    // PREVENT DOUBLE TRIGGER:
    if (hardware->last_tick == tick) return;
    // Mark as updated for this cycle
    hardware->last_tick = tick;
    sr->output(false);
}
template <typename T>
void OutputShiftRegister<T>::enable(uint32_t tick) const{
    // PREVENT DOUBLE TRIGGER:
    if (hardware->last_tick == tick) return;
    // Mark as updated for this cycle
    hardware->last_tick = tick;
    sr->output(true);
}
template <typename T>
void OutputShiftRegister<T>::setIndex(int i){
    index = i;
};

template <typename T>
std::unique_ptr<Output> OutputShiftRegister<T>::clone(){
    return std::make_unique<OutputShiftRegister>(index, sr, hardware);
}
