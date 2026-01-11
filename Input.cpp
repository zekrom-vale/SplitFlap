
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
#include "Input.h"



Input::Input(){};
bool Input::read() const{
    return false;
};
void Input::update() const{};
void Input::setIndex(int i){};
std::unique_ptr<Input> Input::clone(){
    return std::make_unique<Input>();
};


InputPin::InputPin(int p): pin(p){
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);
};

const bool InputPin::read(){
    return gpio_get(pin);
};

std::unique_ptr<Input> InputPin::clone(){
    return std::make_unique<InputPin>(pin);
};

template<typename T>
Mux<T>::Mux(const int r, const std::vector<int> sel):read_pin(r), select_pins(sel){
    gpio_init(read_pin);
    gpio_set_dir(read_pin, GPIO_IN);
    for(int i=0; i<select_pins.size(); i++){
        gpio_init(select_pins[i]);
        gpio_set_dir(select_pins[i], GPIO_OUT);
    }
};

template<typename T>
bool Mux<T>::read(T sel) const{
    for(int i=0; i<select_pins.size(); i++){
        gpio_put(select_pins[i], sel & 1);
        sel=sel>>1;
    }
    return gpio_get(read_pin);
};

template<typename T>
void InputMux<T>::setIndex(int i){
    index = i;
};

template<typename T>
InputMux<T>::InputMux(std::shared_ptr<Mux<T>> m, int i):index(i), mux(m){
};

template<typename T>
bool InputMux<T>::read() const{
    return mux->read(index);
};

template<typename T>
std::unique_ptr<Input> clone(std::shared_ptr<Mux<T>> mux, int index){
    return std::make_unique<InputMux<T>>(mux, index);
}