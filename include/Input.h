#ifndef INPUT_H
#define INPUT_H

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

/*
 * Abstracts the output of data with any type of output direct or indirect
 * This class does nothing on it's own use the extentions instead
 */
class Input{
public:
    Input();

    //Reads the data on the pin or elseware depending on the derived class
    virtual bool read()const;
    //Updates the data if the derived class needs to
    virtual void update()const;

    //Sets the input index
    virtual void setIndex(int i);

    virtual std::unique_ptr<Input> clone();
};

/*
 * Abstracts the simple direct output of pins
 */
class InputPin: public Input{
private:
    const int pin;
public:
    InputPin(int p);
    const bool read();

    std::unique_ptr<Input> clone();
};

template<typename T>
class Mux{
private:
    const int read_pin;
    std::vector<int> select_pins;
public:
    Mux(const int r, const std::vector<int> sel);

    bool read(T sel) const;
};

template<typename T>
class InputMux:public Input{
private:
    std::shared_ptr<Mux<T>> mux;
    int index;
public:
    //Sets the input pin
    void setIndex(int i);
    InputMux(std::shared_ptr<Mux<T>> m, int i);

    bool read() const;

    std::unique_ptr<Input> clone();
};

#endif
