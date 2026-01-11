#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H
#include <cstdint>
#include <string>
#include <algorithm> // Required for std::find
#include <iterator>  // Required for std::distance
#include "stdlib.h"
#include "pico/cyw43_arch.h"
#include "lwip/apps/mqtt.h"
#include "DisplayMessage.h"
#include "SplitFlaps.h"
#include "Interpreter.h"
#include "lwip/apps/sntp.h"

class MqttManager{
private:
    mqtt_client_t* client;
    struct mqtt_connect_client_info_t ci;
    std::string currentTopic;
    SplitFlaps* splitFlaps;
    std::vector<std::string> topic;

    // 1. Callback when a message arrives
    static void mqtt_incoming_publish_cb(void *arg, const char *topic, u32_t tot_len);

    // 2. Callback with the actual text payload
    static void mqtt_incoming_data_cb(void *arg, const u8_t *data, u16_t len, u8_t flags);

public:
    MqttManager(SplitFlaps* sf);

    void start_mqtt(ip_addr_t *server_ip, std::string id, std::vector<std::string> topic_);

    static void mqtt_connection_cb(mqtt_client_t *client, void *arg, mqtt_connection_status_t status);
};

class Wifi{
public:
    static int connect(std::string ssid, std::string pass);
};

#endif