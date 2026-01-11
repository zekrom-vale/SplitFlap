#ifndef CONDUCTOR_H
#include <chrono>
#include <cstdint>
#include <cmath>
#include <chrono>
#include <memory>
#include <time.h>
#include "mutex_fix.h" // IWYU pragma: keep
#include <libcron/Cron.h>
#include <libcron/CronData.h>
#include "pico/aon_timer.h"

#include "Conductor.h"
#define LAMBDA std::function<void(const libcron::TaskInformation&)>


void sync_aon_timer(uint32_t unix_timestamp){
    struct timespec ts;
    ts.tv_sec = unix_timestamp;
    ts.tv_nsec = 0;

    // The function expects a pointer to a CONST timespec
    aon_timer_set_time(&ts);

    // Note: ensure you've called aon_timer_init() once at boot
}


Conductor::Conductor(){};

bool DelayDisplayMessage::operator<(const std::shared_ptr<DelayDisplayMessage> other) const {
    return delay > other->delay; // 'more than' means lower priority
}


std::chrono::system_clock::time_point AonClock::now() {
    struct timespec ts;
    // Get hardware time from RP2350 AON Timer
    if (aon_timer_get_time(&ts) == 0) {
        return std::chrono::system_clock::time_point(
            std::chrono::seconds{ts.tv_sec} + std::chrono::nanoseconds{ts.tv_nsec}
        );
    }
    return std::chrono::system_clock::from_time_t(0);
};

/*
 * Checks if there is any pending messages and queues them to the display
 * Indirectly calls display(msg), postDisplay(msg), and displayNow(activeMessage);
 */
void Conductor::tick(){
    auto now = std::chrono::system_clock::now();
    //Loop through all the delayed messages
    for(auto d = delay.top(); d != nullptr && d->delay<=now; ){
        //Call function
        delay.top()->function();
        //Remove it
        delay.pop();
    }
    cron.tick();
}

void Conductor::schedule(std::string cronstring, LAMBDA function){
    cron.add_schedule("task name", cronstring, function);
}

void Conductor::schedule(uint64_t delayS, std::function<void()> function){
    auto now = std::chrono::system_clock::now();
    std::chrono::seconds duration_to_add(delayS);
    delay.push(std::make_shared<DelayDisplayMessage>(
        now+duration_to_add, function)
    );
}

void Conductor::schedule(std::chrono::system_clock::time_point when, LAMBDA function){
    std::string cron_ = Conductor::getCronString(when);
    schedule(cron_, function);
}
#endif
