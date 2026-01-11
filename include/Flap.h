#ifndef FLAP_H
#define FLAP_H
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "StepperMotor.cpp"
#include "Output.h"
#include "Input.h"
#include  <cstdlib>
#include <chrono>
#include <memory>

#include "stdlib.h"
#include "pico/time.h"
struct timeWrapper{
  Flap* flap;
  std::chrono::system_clock::time_point time;
  timeWrapper(Flap* flap_, std::chrono::system_clock::time_point time_);
};

class Flap{
private:
    bool timeout;
    bool calibration;
    bool currentlyrotating = false;
    bool hiatusFlag = false;
    const uint8_t AMOUNTFLAPS;
    uint8_t displayedLetter=UINT8_MAX; //currently shown letter //WARNING 254 max flaps
    uint8_t desiredLetter=0; //letter to be shown
    uint8_t calOffset;       //Offset for calibration in steps
    uint8_t hiatus = 0;
    const int_fast8_t ROTATIONDIRECTION; //-1 for reverse direction
    const uint8_t OVERHEATINGTIMEOUT; //timeout in seconds to avoid overheating of stepper. After starting rotation, the counter will start. Stepper won't move again until timeout is passed
    uint16_t hiatusA = 0;
    uint16_t hiatusB = 0;
    uint16_t guess = 1;
    uint16_t I; //Index for itteration
    const uint16_t index;
    int stepperSpeed=10; //current speed of stepper, value only for first homing


    float missedSteps=0; //cummulate steps <1, to compensate via additional step when reaching >1
    std::chrono::system_clock::time_point lastRotation;
    const std::unique_ptr<Input> hall;
    const std::unique_ptr<StepperMotor> MOTOR;


public:
    std::string letter;
    Flap(
        std::unique_ptr<StepperMotor> motor,
        std::unique_ptr<Input> h,
        const int flaps,
        const int dir,
        const int idx,
        std::string l,
        int cal=0
    );

    Flap(
        std::unique_ptr<StepperMotor> manager, std::unique_ptr<Input> h, const int idx, std::string l, int flaps=45, int cal=0);
    void queueLetter(char lett);
    void queuePosition(int pos);
    bool isSameLetter() const;
    int getIndex() const;
    void setSpeed();
    void queueSpeed(int speed);
    bool isRotating() const;
    void calibrateStart();
    bool calibratePart(bool hiatusCalibrate);
    bool isTimedOut() const;
    void startMotor();
    void stopMotor();
    bool rotateToLetterStart(bool calibrate = false);
    bool rotateToLetterPart();
    void setOffset(int offset);
    void rotateToLetterEnd();
    bool updateStep();
    bool isSteping() const;
    void enable(uint32_t tick = 0);
    void disable(uint32_t tick = 0);
    void update(uint32_t tick = 0);
    static void update(std::vector<Flap*> flaps);
    static uint32_t flip(std::vector<Flap*> flaps, uint32_t tick = 0, bool calibrate = false, bool hiatusCalibrate = false);
};
#endif