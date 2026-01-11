#include <climits>
#include <cstdint>
#include <vector>
#include <cstdint>
#include <pico/types.h>
#include "stdlib.h"
#include "pico/time.h"
#include "output.cpp"
#include <memory>

// StepperMotor.h
#ifndef STEPPER_MOTOR_H
#define STEPPER_MOTOR_H

#define MICROS to_us_since_boot(get_absolute_time())

struct StepperMotorType{
    uint64_t delayUs;
    uint16_t coils;
    uint16_t steps;
    uint16_t TimeoutS; //TODO
    std::vector<uint8_t> step_sequence;

    StepperMotorType(uint8_t TimeoutS_, uint64_t delayUs_, uint16_t coils_, uint16_t steps_, std::vector<uint8_t> step_sequence_)
        :TimeoutS(TimeoutS_), delayUs(delayUs_), coils(coils_), steps(steps_), step_sequence(step_sequence_){};
};

class StepperMotor{
public:
    const std::unique_ptr<Output> output; // Pointer to the output manager
private:

    // Motion State
    int current_sequence_step = 0; // 0 to 3 index of STEP_SEQUENCE
    int steps_remaining = 0;      // Steps left in the movement
    uint64_t last_step_time_us = MICROS;    // For speed control
    std::shared_ptr<StepperMotorType> type;
    uint64_t delay_us;

public:
    // Constructor requires an output
    StepperMotor(std::unique_ptr<Output>  outputManager, std::shared_ptr<StepperMotorType> type_):output(std::move(outputManager)), type(type_){
        delay_us = type_->delayUs;
    }

    int getSteps() const{
        return type->steps;
    }

    void enable(uint32_t tick = 0){
        output->enable(tick);
    }
    void disable(uint32_t tick = 0){
        output->disable(tick);
    }
    void update(uint32_t tick = 0){
        output->update(tick);
    }

    void move(uint64_t steps){
        steps_remaining = steps;
    }

    bool isSteping() const{
        return steps_remaining != 0;
    }

    // Core update function called from the main loop/timer
    bool updateStep(){
        if (!isSteping()) return false;

        uint64_t current_time=MICROS;
        if (current_time - last_step_time_us < delay_us) return false;
        // Determine direction and update sequence
        if (steps_remaining > 0) { // Forward
            current_sequence_step = (current_sequence_step + 1) % type->coils;
            steps_remaining--;
        } else { // Reverse
            current_sequence_step = (current_sequence_step + type->coils - 1) % type->coils;
            steps_remaining++; // steps_remaining moves toward 0 from a negative number
        }
        last_step_time_us = current_time;

        // Apply the new coil pattern to the global shift register state
        startMotor();
        return true;
    }

    void startMotor(){
        uint8_t state = type->step_sequence[current_sequence_step];

        output->send(state);
    }

    void stopMotor(){
        output->send(static_cast<uint8_t>(0));
    }

    void setSpeed(uint64_t sps){
        if(sps<0)delay_us = LONG_MAX; // Stop
        else if(sps==0)delay_us = 1000000; // 1 step per second
        else delay_us = 1000000L / sps; // 1,000,000L ensures long division
    }

    int getCoils(){
        return type->coils;
    }
};
#endif
