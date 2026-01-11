#ifndef DISPLAY_MESSAGE_H
#define DISPLAY_MESSAGE_H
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
 * This class holds the needed components to display the message
 * It is used by all abstractions to display the message
 */
struct DisplayMessage{
    //The text to display
    std::string text;
    //The command that alters the message
    std::string cmd;
    //priority of the message higher is more priority
    uint8_t priority;
    //Speed up the search assuming that all alfanumerics are valid
    bool assumeAlfaNumeric = true;
    //Do not save this to the priority queue
    bool disposable = false;
    //Duration in seconds to display the message
    uint32_t durationS;
    //When to discard the message
    std::chrono::system_clock::time_point staleAt;
    //Split flap it belongs to
    SplitFlapSection* splitFlap;
    //Function to be called by the display arbiter
    std::function<void(std::shared_ptr<DisplayMessage>)> function;

    /*
     * Clones the message so it can be used in parts
     */
    std::shared_ptr<DisplayMessage> clone();

    // Overload the less than operator for max-heap behavior
    bool operator<(std::shared_ptr<DisplayMessage> other) const;

    // Overload the le than operator
    bool operator<=(std::shared_ptr<DisplayMessage> other) const;

    // Overload the ge than operator
    bool operator>=(std::shared_ptr<DisplayMessage> other) const;
    // Overload the greater than operator
    bool operator>(std::shared_ptr<DisplayMessage> other) const;

    /*
     * Creates a new display message
     */
    DisplayMessage(
        std::string cmd_, std::string text_,
        uint8_t priority_, uint32_t durationS_,
        bool disposable_ = false,
        std::chrono::system_clock::time_point staleAt_ = std::chrono::system_clock::now());
};

#endif