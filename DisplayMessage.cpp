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
/*
 * This class holds the needed components to display the message
 * It is used by all abstractions to display the message
 */
/*
* Clones the message so it can be used in parts
*/
std::shared_ptr<DisplayMessage> DisplayMessage::clone(){
    std::shared_ptr<DisplayMessage> clone = std::make_shared<DisplayMessage>(cmd, text, priority, durationS, disposable, staleAt);

    return clone;
};

// Overload the less than operator for max-heap behavior
bool DisplayMessage::operator<(std::shared_ptr<DisplayMessage> other) const {
    return priority < other->priority; // Elements with higher priority value are greater
};

// Overload the le than operator
bool DisplayMessage::operator<=(std::shared_ptr<DisplayMessage> other) const {
    return priority <= other->priority;
};

// Overload the ge than operator
bool DisplayMessage::operator>=(std::shared_ptr<DisplayMessage> other) const {
    return priority >= other->priority;
};
// Overload the greater than operator
bool DisplayMessage::operator>(std::shared_ptr<DisplayMessage> other) const {
    return priority > other->priority;
};

/*
    * Creates a new display message
    */
DisplayMessage::DisplayMessage(
    std::string cmd_, std::string text_,
    uint8_t priority_, uint32_t durationS_,
    bool disposable_ = false,
    std::chrono::system_clock::time_point staleAt_ = std::chrono::system_clock::now())
:
    cmd(cmd_), text(text_),
    priority(priority_), durationS(durationS_),
    disposable(disposable_),
    staleAt(staleAt_){};
