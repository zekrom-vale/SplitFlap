#ifndef NTP_UTILS_H
#define NTP_UTILS_H

#include <cstdint>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Sets the RP2350 AON Timer using NTP coordinates.
 * * @param sec Seconds since NTP epoch (1900)
 * @param frac Fractional seconds (currently unused in calendar sync)
 */
void SET_SYSTEM_TIME_NTP(uint32_t sec, uint32_t frac);

#ifdef __cplusplus
}
#endif

#endif // NTP_UTILS_H