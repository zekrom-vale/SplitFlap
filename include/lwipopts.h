// Inside lwipopts.h
#ifdef __cplusplus
extern "C" {
#endif

void your_set_time_function(unsigned int sec, unsigned int frac);

#ifdef __cplusplus
}
#endif

#define SNTP_SET_SYSTEM_TIME_NTP(sec, frac) SET_SYSTEM_TIME_NTP(sec, frac)

// Enable DNS
#define LWIP_DNS                        1

// Allow enough DNS entries and at least one simultaneous resolution
#define DNS_TABLE_SIZE                  2
#define DNS_MAX_SERVERS                 2

// SNTP requires DNS to be enabled if you use a hostname
#define SNTP_SERVER_DNS                 1

#define NO_SYS                      1
#define LWIP_SOCKET                 0
#define LWIP_NETCONN                0

// SNTP Configuration
#define SNTP_SUPPORT                1
#define SNTP_SERVER_DNS             1
#define SNTP_CHECK_RESPONSE         1
#define SNTP_UPDATE_DELAY           3600000 
#define SNTP_STARTUP_DELAY          0
// Ensure there are enough timers for SNTP and MQTT
#define MEMP_NUM_SYS_TIMEOUT        (LWIP_NUM_SYS_TIMEOUT_INTERNAL + 3) 
