#ifndef SPLIT_FLAP_SECTION_H
#define SPLIT_FLAP_SECTION_H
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


/*
 * This represents and controls section on the splitflap
 * Thanks to this abstraction it can:
 * * Scedule messages
 * * Display messages based on priority and display messages later if they are not priority
 * * If the mesage is too long it will shift the message out
 * * Can format the message with the time or date
 * * Able to format left center right or auto if not all flaps have the same characters
 */
class SplitFlapSection{

private:
    int size;
    std::shared_ptr<Conductor> conductor;
    std::shared_ptr<DisplayArbiter> arbiter;
    std::vector<std::unique_ptr<Flap>> flaps;

    /*
     * Directly displays the message to the abstraction of the flaps
     */
    void directDisplay(std::shared_ptr<DisplayMessage> msg);

    /*
     * Tries to auto fit the string to a valid set of motors
     * Returns the number of leading spaces, -1 if not able to do so
     */
    int autoFit(std::shared_ptr<DisplayMessage> msg, int alignment = 0);

    /*
     * Formats the string
     * WARNING the string passed may be changed
     */
    void format(std::string& str);

    void postDisplay(std::shared_ptr<DisplayMessage> msg);

    int alignment(std::shared_ptr<DisplayMessage> msg);

public:
    /*
     * Displays the message now, should only be called from DisplayArbiter::postMessage(DisplayMessage* incoming)
     */
    void displayNow(std::shared_ptr<DisplayMessage> msg);

    SplitFlapSection(std::shared_ptr<Conductor> conductor_);

    void create(
        std::unique_ptr<Output> output,
        std::unique_ptr<Input> input,
        std::shared_ptr<StepperMotorType> type,
        std::string l,
        int numFlaps = 45
    );

    void add(std::unique_ptr<Flap> flap);

    std::vector<Flap*> getFlaps();

    void calibrate(uint32_t tick = 0);

    int getSize();

    void flip(uint32_t tick = 0);

    /*
     * Displays the message if it has a higher priority than the current message
     * If there is too much text the text will be shifted in with the Conductor
     * WARNING Does not bind msg->splitFlap=this;
     */
    void display(std::shared_ptr<DisplayMessage> msg);

    /*
     * Scedules the message for later
     * WARNING Does not bind msg->splitFlap=this;
     */
    void sceduleDisplay(std::shared_ptr<DisplayMessage> msg, std::string cronStr);

    /*
     * Is the split flap fliping?
     */
    bool isFlipping();

    /*
     * Are there pending changes to the display?
     */
    bool pendingChanges();
};

#endif