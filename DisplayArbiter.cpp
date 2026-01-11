#include <cstdlib>
#include <cmath>
#include "Flap.h"
#include "Output.h"
#include "Input.h"
#include "stdlib.h"
#include "DisplayArbiter.h"
#include "SplitFlaps.h"
#include "SplitFlapSection.h"
#include "DisplayMessage.h"
#include <chrono>
#include <ctime>

DisplayArbiter::DisplayArbiter(SplitFlapSection* sec):section(sec){};

/*
 * Displays the given message or a message with more priority
 */
void DisplayArbiter::postMessage(std::shared_ptr<DisplayMessage> incoming = nullptr){
    bool delta = false;
    if(incoming == nullptr){} //Do nothing
    //If disposable try to replace the message if it fails delete the incoming message
    else if(!replaceMessage(incoming)){
        if(!incoming->disposable)queue->push(incoming);
    }
    //If to be kept push it to the queue and have it deal with it
    else delta = true;
    //If its not empty
    if(!queue->empty()){
        //Get it and try to replace the message
        auto q = pop();
        //If not add it back to the queue
        if(q!=nullptr){
            if(!replaceMessage(q))queue->push(q);
            else delta = true;
        }
    }
    // Call the function of the active message if there was a change
    if(delta)activeMessage->function(activeMessage);
};

/*
 * Gets the first non stale message
 */
std::shared_ptr<DisplayMessage> DisplayArbiter::pop(){
    auto now = std::chrono::system_clock::now();
    while(true){
        if(queue->empty())return nullptr;
        if(now >= queue->top()->staleAt){
            queue->pop();
        }
        else{
            auto q = queue->top();
            queue->pop();
            return q;
        }
    }
};

/*
 * Replaces the current message with the given one if it has greater priority, the other is stale, or null
 */
bool DisplayArbiter::replaceMessage(std::shared_ptr<DisplayMessage> incoming){
    auto now = std::chrono::system_clock::now();
    bool test=activeMessage == nullptr || incoming >= activeMessage || now >= activeMessage->staleAt;
    if(test){
        activeMessage = incoming;
        //Change the meaning of staleAt to when the message expires
        std::chrono::seconds dur(activeMessage->durationS);
        activeMessage->staleAt = now + dur;

    }
    return test;
};

void DisplayArbiter::tick(){
    postMessage();
};
