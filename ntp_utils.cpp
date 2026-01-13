#include <ctime>
#include "pico/aon_timer.h"
#include "include/ntp_utils.h"
#include <cstdint>

// NTP epoch offset (seconds between 1900 and 1970)
#define NTP_MSG_BASE 2208988800UL

extern "C" {
    void SET_SYSTEM_TIME_NTP(uint32_t sec, uint32_t frac) {
        // 1. Convert NTP seconds (since 1900) to Unix time (since 1970)
        // We use time_t which is typically 64-bit on RP2350/Pico SDK
        time_t unix_time = (time_t)(sec - NTP_MSG_BASE);

        // 2. Convert to calendar format (UTC)
        // gmtime returns a pointer to a static struct tm
        struct tm *utc = gmtime(&unix_time);

        // 3. Start/Set the AON Timer using the calendar API
        // This persists across most reset states on the RP2350
        aon_timer_start_calendar(utc);
    }
}