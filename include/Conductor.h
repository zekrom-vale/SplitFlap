#ifndef CONDUCTOR_H
#define CONDUCTOR_H
#include <cstdint>
#include <cmath>
#include <chrono>
#include "mutex_fix.h" // IWYU pragma: keep
#include <libcron/Cron.h>
#include <libcron/CronData.h>
#include <memory>
#include <queue>

#define LAMBDA std::function<void(const libcron::TaskInformation&)>


void sync_aon_timer(uint32_t unix_timestamp);

struct AonClock {
    static std::chrono::system_clock::time_point now();
};

struct DelayDisplayMessage{
    std::chrono::system_clock::time_point delay;
    std::function<void()> function;

    DelayDisplayMessage(
        std::chrono::system_clock::time_point delay_,
        std::function<void()> function_):delay(delay_), function(function_){};

    // Overload the less than operator for max-heap behavior (highest priority at top)
    bool operator<(const std::shared_ptr<DelayDisplayMessage> other) const;
};

class Conductor{
private:
    // This tells libcron: "Use AonClock::now() instead of the standard system clock"
    libcron::Cron<AonClock> cron;
    //Queue
    std::priority_queue<std::shared_ptr<DelayDisplayMessage>> delay;
public:
    Conductor();

    void tick();

    void schedule(std::string cronstring, LAMBDA function);

    static std::string getCronString(std::chrono::system_clock::time_point when);

    void schedule(uint64_t delayS, std::function<void()> function);

    void schedule(std::chrono::system_clock::time_point when, LAMBDA function);
};


#endif
