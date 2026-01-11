#include <cstdlib>
#include <cmath>
#include "flap.cpp"
#include "output.cpp"
#include "stdlib.h"
#include <queue>

#ifndef ARBITER_H
#define ARBITER_H
class SplitFlapSection;
struct DisplayMessage;


/*
 * Manages the priority of the display messages
 * If the message is a low priority it will save it to a priority queue if it is not set to be discarded
 * Any messages that become stale will be discarded
 */
class DisplayArbiter{
private:
    std::priority_queue<std::shared_ptr<DisplayMessage>>* queue;
    std::shared_ptr<DisplayMessage> activeMessage = nullptr;
    SplitFlapSection* section;
    bool replaceMessage(std::shared_ptr<DisplayMessage> incoming);
    std::shared_ptr<DisplayMessage> pop();
public:
    DisplayArbiter(SplitFlapSection* sec);
    void postMessage(std::shared_ptr<DisplayMessage>incoming) ;
    void tick();
};
#endif
