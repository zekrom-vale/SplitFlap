#include <climits>
#include <cstdint>
#include <vector>
#include <cstdint>
#include <pico/types.h>
#include "stdlib.h"
#include "pico/time.h"
#include "Output.h"
#include <memory>
#include "StepperMotor.h"

StepperMotorType::StepperMotorType(uint8_t TimeoutS_, uint64_t delayUs_, uint16_t coils_, uint16_t steps_, std::vector<uint8_t> step_sequence_)
        :TimeoutS(TimeoutS_), delayUs(delayUs_), coils(coils_), steps(steps_), step_sequence(step_sequence_){};


StepperMotor::StepperMotor(std::unique_ptr<Output>  outputManager, std::shared_ptr<StepperMotorType> type_):output(std::move(outputManager)), type(type_){
    delay_us = type_->delayUs;
};

int StepperMotor::getSteps() const{
    return type->steps;
};

void StepperMotor::enable(uint32_t tick = 0){
    output->enable(tick);
};
void StepperMotor::disable(uint32_t tick = 0){
    output->disable(tick);
};
void StepperMotor::update(uint32_t tick = 0){
    output->update(tick);
};

void StepperMotor::move(uint64_t steps){
    steps_remaining = steps;
};

bool StepperMotor::isSteping() const{
    return steps_remaining != 0;
};

// Core update function called from the main loop/timer
bool StepperMotor::updateStep(){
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
};

void StepperMotor::startMotor(){
    uint8_t state = type->step_sequence[current_sequence_step];

    output->send(state);
};

void StepperMotor::stopMotor(){
    output->send(static_cast<uint8_t>(0));
};

void StepperMotor::setSpeed(uint64_t sps){
    if(sps<0)delay_us = LONG_MAX; // Stop
    else if(sps==0)delay_us = 1000000; // 1 step per second
    else delay_us = 1000000L / sps; // 1,000,000L ensures long division
};

int StepperMotor::getCoils(){
    return type->coils;
};