#include <ctime>
#include "pico/aon_timer.h"

// NTP epoch offset (seconds between 1900 and 1970)
#define NTP_MSG_BASE 2208988800UL

extern "C" {
    void SET_SYSTEM_TIME_NTP(uint32_t sec, uint32_t frac) {
        // 1. Convert NTP seconds (since 1900) to Unix time (since 1970)
        time_t unix_time = sec - NTP_MSG_BASE;

        // 2. Convert to calendar format (UTC)
        struct tm *utc = gmtime(&unix_time);

        // 3. Start/Set the AON Timer using the calendar API
        // This is the new recommended way for Pico 2 (RP2350)
        aon_timer_start_calendar(utc);

        // Optional: The AON timer may need a tiny synchronization delay
        // but aon_timer_start_calendar is generally synchronous.
    }
}
