#ifndef MUTEX_FIX_H
#define MUTEX_FIX_H

#include <mutex>

// If the compiler still complains about missing recursive_mutex:
namespace std {
    class recursive_mutex {
    public:
        void lock() { /* Pico-specific: hardware_alarm_claim/disabling interrupts if needed */ }
        void unlock() {}
        bool try_lock() { return true; }
    };
}

#endif
