#ifndef STEPPER_MOTOR_H
#define STEPPER_MOTOR_H
#include <climits>
#include <cstdint>
#include <vector>
#include <cstdint>
#include <pico/types.h>
#include "stdlib.h"
#include "pico/time.h"
#include "Output.h"
#include <memory>

// StepperMotor.h
#define MICROS to_us_since_boot(get_absolute_time())

struct StepperMotorType{
    uint64_t delayUs;
    uint16_t coils;
    uint16_t steps;
    uint16_t TimeoutS; //TODO
    std::vector<uint8_t> step_sequence;

    StepperMotorType(uint8_t TimeoutS_, uint64_t delayUs_, uint16_t coils_, uint16_t steps_, std::vector<uint8_t> step_sequence_);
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
    StepperMotor(std::unique_ptr<Output>  outputManager, std::shared_ptr<StepperMotorType> type_);
    

    int getSteps() const;

    void enable(uint32_t tick = 0);
    void disable(uint32_t tick = 0);
    void update(uint32_t tick = 0);

    void move(uint64_t steps);

    bool isSteping() const;

    // Core update function called from the main loop/timer
    bool updateStep();

    void startMotor();

    void stopMotor();

    void setSpeed(uint64_t sps);

    int getCoils();
};
#endif
