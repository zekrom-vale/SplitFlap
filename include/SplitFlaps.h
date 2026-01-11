#ifndef SPLIT_FLAPS_H
#define SPLIT_FLAPS_H
#include <cstdint>
#include <ctime>
#include <string>
#include <format>
#include <chrono>
#include <cstdlib>
#include <vector>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <ctime>
#include <memory>
#include "pico/time.h"
#include "pico/mutex.h"
#include "Flap.h"
#include "Output.h"
#include "stdlib.h"
#include "Conductor.h"
#include "DisplayArbiter.h"
#include "DisplayMessage.h"
#include "SplitFlapSection.h"


/*
 * A collection of SplitFlaps that flip in paralell
 * This makes it easy to have parts of the SplitFlap that are treated as indipendent parts
 * Also, it does not care how the motors are connected with the Input / Output abstraction
 * Usefull for multi line split flaps
 */
class SplitFlaps{
private:
    std::vector<std::unique_ptr<SplitFlapSection>> splitFlap;
    std::vector<Flap*> flaps; //Borrowed pointers
    std::shared_ptr<Conductor> conductor;
    mutex_t mutex;

public:
    SplitFlaps(std::shared_ptr<Conductor> conductor_);
    void mutex_enter_blocking();
    void mutex_exit();
    void newSection();
    void create(int index, std::unique_ptr<Output> output, std::unique_ptr<Input> input, std::shared_ptr<StepperMotorType> type, std::string l, int numFlaps = 45);
    void add(int index, std::unique_ptr<Flap> flap);
    SplitFlapSection* getSplitFlap(int index);
    Flap* getFlap(int index, int jindex);
    std::vector<Flap*> getFlaps(int index);
    void display(int index, std::shared_ptr<DisplayMessage> msg);
    void display(std::vector<std::shared_ptr<DisplayMessage>> msges);
    void sceduleDisplay(int index, std::shared_ptr<DisplayMessage> msg, std::string cronStr);
    uint32_t calibrate(uint32_t tick = 0);
    uint32_t flip(uint32_t tick = 0);
    uint32_t tick(uint32_t tick = 0);
    void done();
    bool isFlipping();
    bool pendingChanges();
    int size();
    int sections();
};
#endif