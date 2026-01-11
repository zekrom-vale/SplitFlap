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
#include "SplitFlapSection.h"
#include "DisplayMessage.h"
#include "SplitFlaps.h"

/*
 * A collection of SplitFlaps that flip in paralell
 * This makes it easy to have parts of the SplitFlap that are treated as indipendent parts
 * Also, it does not care how the motors are connected with the Input / Output abstraction
 * Usefull for multi line split flaps
 */
/*
    * Creates a new splitflaps
    */
SplitFlaps::SplitFlaps(std::shared_ptr<Conductor> conductor_):conductor(conductor_){
    mutex_init(&mutex);
};

/*
    * Locks the mutex to prevent multi threaded issues
    */
void SplitFlaps::mutex_enter_blocking(){
    ::mutex_enter_blocking(&mutex);
};

/*
    * Unlockes the mutex
    */
void SplitFlaps::mutex_exit(){
    ::mutex_exit(&mutex);
};

/*
    * Creates a new split flap section
    */
void SplitFlaps::newSection(){
    splitFlap.push_back(std::make_unique<SplitFlapSection>(conductor));
};

/*
    * Creates a new flap for the split flap at index
    */
void SplitFlaps::create(int index, std::unique_ptr<Output> output, std::unique_ptr<Input> input, std::shared_ptr<StepperMotorType> type, std::string l, int numFlaps = 45){
    splitFlap[index]->create(std::move(output), std::move(input), type, l, numFlaps);
};

/*
    * Adds a new flap to the split falp at the given index
    */
void SplitFlaps::add(int index, std::unique_ptr<Flap> flap){
    splitFlap[index]->add(std::move(flap));
};


/*
    * Returns a pointer to the split flap section at the given index
    */
SplitFlapSection* SplitFlaps::getSplitFlap(int index){
    return splitFlap[index].get();
};

/*
    * Gets the flap for the given split flap at the index and the flap at jindex
    */
Flap* SplitFlaps::getFlap(int index, int jindex){
    return splitFlap[index]->getFlaps().at(jindex);
};

/*
    * Returns all flaps of the given split flap at the index
    */
std::vector<Flap*> SplitFlaps::getFlaps(int index){
    return splitFlap.at(index)->getFlaps();
};

/*
    * Sends the msg object to the split flap display manager and
    * displays the given message if it has a higher priotity than any queued
    */
void SplitFlaps::display(int index, std::shared_ptr<DisplayMessage> msg){
    msg->splitFlap = splitFlap[index].get();
    splitFlap[index]->display(msg);
};

/*
    * Sends the msg objects to the split flap dispaly managers
    */
void SplitFlaps::display(std::vector<std::shared_ptr<DisplayMessage>> msges){
    for (int i; i<splitFlap.size() && i<msges.size(); i++) {
        display(i, msges[i]);
    }
};

/*
    * Scedules the message for later
    */
void SplitFlaps::sceduleDisplay(int index, std::shared_ptr<DisplayMessage> msg, std::string cronStr){
    msg->splitFlap = splitFlap[index].get();
    splitFlap[index]->sceduleDisplay(msg, cronStr);
};

/*
    * Callibrates the splitflaps all at once
    * Should be called before displaying any characters
    */
uint32_t SplitFlaps::calibrate(uint32_t tick = 0){
    Flap::flip(flaps, tick, true, true);
    sleep_ms(6000);
    return Flap::flip(flaps, tick, true, false);
};

/*
    * Direct way to flit the split flaps
    * Inteded to be called indirectly though abstraction
    */
uint32_t SplitFlaps::flip(uint32_t tick = 0){
    return Flap::flip(flaps, tick);
};

/*
    * Ticks the conductor and may update the display if there are pending changes
    * Blocks until the flipping is done
    */
uint32_t SplitFlaps::tick(uint32_t tick = 0){
    conductor->tick();
    //Change detector
    if(pendingChanges() && !isFlipping()){
        flip(++tick);
    }
    return tick;
};

/*
    * Call this when you are done changing the internal structure
    * Sets the flaps to be checked
    */
void SplitFlaps::done(){
    flaps.clear();
    for (int i; i<splitFlap.size(); i++) {
        auto flap_ = splitFlap[i]->getFlaps();
        flaps.insert(flaps.end(), flap_.begin(), flap_.end());
    }
};

/*
    * Checks if any of the flaps are rotating
    */
bool SplitFlaps::isFlipping(){
    for(int i=0; i<flaps.size(); i++){
        if(flaps[i]->isRotating())return true;
    }
    return false;
};

/*
    * Checks if there are pending changes that need to be commited to the display
    */
bool SplitFlaps::pendingChanges(){
    for(int i=0; i<flaps.size(); i++){
        if(!flaps[i]->isSameLetter())return true;
    }
    return false;
};

/*
    * Returns the ammount of flaps in the split flap
    */
int SplitFlaps::size(){
    return flaps.size();
};

/*
    * Returns the ammount of SplitFlapSection's
    */
int SplitFlaps::sections(){
    return splitFlap.size();
};