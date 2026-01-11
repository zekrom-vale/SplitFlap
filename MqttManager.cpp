#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H
#include <cstdint>
#include <string>
#include <algorithm> // Required for std::find
#include <iterator>  // Required for std::distance
#include "stdlib.h"
#include "pico/cyw43_arch.h"
#include "lwip/apps/mqtt.h"
#include "SplitFlap.cpp"
#include "Interpreter.cpp"
#include "lwip/apps/sntp.h"

void start_sntp() {
    sntp_setoperatingmode(SNTP_OPMODE_POLL); // CRITICAL: Use POLL for NO_SYS=1
    sntp_setservername(0, "pool.ntp.org");
    sntp_init();
}


class MqttManager{
private:
    mqtt_client_t* client;
    struct mqtt_connect_client_info_t ci;
    std::string currentTopic;
    SplitFlaps* splitFlaps;
    std::vector<std::string> topic;

    // 1. Callback when a message arrives
    static void mqtt_incoming_publish_cb(void *arg, const char *topic, u32_t tot_len) {
        MqttManager* self = (MqttManager*)arg;
        self->currentTopic = std::string(topic);
    }

    // 2. Callback with the actual text payload
    static void mqtt_incoming_data_cb(void *arg, const u8_t *data, u16_t len, u8_t flags) {
        MqttManager* self = (MqttManager*)arg;
        std::string payload((const char*)data, len);

        json jsonObj = Interpreter::decode(payload);
        std::string letters=Interpreter::getLetters(jsonObj);
        if(letters.empty()){
            std::shared_ptr<DisplayMessage> msg = Interpreter::getMsg(jsonObj);
            std::string cron = Interpreter::getCron(jsonObj);
            auto section = Interpreter::getSection(jsonObj);

            if(section==UINT8_MAX){
                auto it = std::find(self->topic.begin(), self->topic.end(), self->currentTopic);
                if(it != self->topic.end()){
                    section = std::distance(self->topic.begin(), it) % self->splitFlaps->sections();
                }
            }

            self->splitFlaps->mutex_enter_blocking();
            if(cron.empty()){
                self->splitFlaps->sceduleDisplay(section, msg, cron);
            }
            else {
                self->splitFlaps->display(section, msg);
            }

            self->splitFlaps->mutex_exit();
            sleep_ms(1000);
        }
        else{
            self->splitFlaps->mutex_enter_blocking();
            uint8_t motor = Interpreter::getMotor(jsonObj);
            uint8_t section = Interpreter::getSection(jsonObj);
            self->splitFlaps->getSplitFlap(section)->getFlaps()[motor]->letter = letters;
            self->splitFlaps->mutex_exit();
        }
    }

public:
    MqttManager(SplitFlaps* sf) : splitFlaps(sf) {
        client = mqtt_client_new();
    }

    void start_mqtt(ip_addr_t *server_ip, std::string id, std::vector<std::string> topic_){
        topic = topic_;
        //start sntp
        start_sntp();
        // 1. Create the client structure
        mqtt_client_t* client = mqtt_client_new();

        // 2. Define the broker address (e.g., 192.168.1.50)

        struct mqtt_connect_client_info_t ci;
        memset(&ci, 0, sizeof(ci));
        ci.client_id = id.c_str();
        ci.keep_alive = 60;
        ci.client_user = NULL;
        ci.client_pass = NULL;

        // 3. SECURE THE STACK: Before calling lwIP functions from your main code,
        // you MUST lock the background architecture.
        cyw43_arch_lwip_begin();

        mqtt_set_inpub_callback(client, mqtt_incoming_publish_cb, mqtt_incoming_data_cb, this);

        err_t err = mqtt_client_connect(client, server_ip, 1883,
                                        mqtt_connection_cb, this, &ci);

        cyw43_arch_lwip_end(); // Release the lock

        if (err != ERR_OK) {
            // Handle immediate allocation errors
        }
    }

    static void mqtt_connection_cb(mqtt_client_t *client, void *arg, mqtt_connection_status_t status) {
        if (status == MQTT_CONNECT_ACCEPTED) {
            MqttManager* self = (MqttManager*)arg;
            // Subscribe to your topics
            for (auto top:self->topic){
                mqtt_sub_unsub(client, top.c_str(), 1, NULL, NULL, 1);
            }
        }
    }
};

class Wifi{
public:
    static int connect(std::string ssid, std::string pass){
        if(cyw43_arch_init())return -1;
        // Set up the board in Station (client) mode
        cyw43_arch_enable_sta_mode();
        if (cyw43_arch_wifi_connect_blocking(
            ssid.c_str(),
            pass.c_str(),
            CYW43_AUTH_WPA2_MIXED_PSK)
        )return -1;
        return 0;
    }
};


#endif
