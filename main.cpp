//#define SERIAL_ENABLE // uncomment for serial debug communication
//#define TEST_ENABLE   // uncomment for Test mode. Rotates through a few character to make sure unit is working. These characters should be displayed in the correct order: " ZEKR?0384"

//Uses the Raspberry Pi Pico 2W
//May work with the Pico 1 if AON clock is swapped to the RTC
//https://www.pishop.us/product/raspberry-pi-pico-2w-with-header/?searchid=0&search_query=pico

#include <cstdint>
#include <cstdio>
#include <string>
#include <memory>
#include "stdlib.h"
#include <lwip/ip4_addr.h>
#include "pico/multicore.h"
#include <pico/time.h>
#include "include/Flap.h"
#include "include/SplitFlaps.h"
#include "include/SplitFlapSection.h"
#include "include/DisplayMessage.h"
#include "include/StepperMotor.h"
#include "include/Conductor.h"
#include "include/StepperMotor.h"
#include "include/MqttManager.h"
#include "include/ntp_utils.h"

//#define OVERRIDE_JSON
#define TEST_ENABLE

#ifndef OVERRIDE_JSON
#include "Creator.h"
#define FILE "/config.json"
std::unique_ptr<SplitFlaps> splitFlaps;
#else
#define SSID "ssid"
#define PASS "pass"
//In c++ decleration overiding the JSON file
#include "ShiftRegister.h"
//TODO define correct pins

//Motors
std::shared_ptr<StepperMotorType> MOTOR = std::make_shared<StepperMotorType>(2000, 4, 2038, std::vector<uint8_t>({1,2,4,8}));
#define MOTORS 12

//ShiftRegister Pins
#define OE 4
#define DATA 3
#define CLOCK 2
#define LATCH 1
#define ceil(v) static_cast<int>(v+0.5) //Ceiling functiuon
#define SR  ceil(MOTORS*MOTOR->coils/8.0) //Deal with SR bytes not divisable by 8 by rounding up
std::shared_ptr<ShiftRegister> manager= std::make_shared<ShiftRegister>(DATA, CLOCK, LATCH, OE, SR);

//Hall pins
const std::vector<int> SELECT_PIN = {1,2,3,4};
#define READ_PIN 0
#define muxtype uint32_t
std::shared_ptr<Mux<muxtype>> mux = std::make_shared<Mux<muxtype>>(READ_PIN, SELECT_PIN);

std::unique_ptr<SplitFlaps> splitFlaps = std::make_unique<SplitFlaps>(std::make_shared<Conductor>());
#endif
uint32_t tick = 0;

//Pull up decleration
extern void loopServer();
extern void loopFlap();
int main(){
#ifdef OVERRIDE_JSON
    std::shared_ptr<Hardware> hw = std::make_shared<Hardware>();
    splitFlaps->newSection();
    for (int i=0; i<MOTORS; i++) {
        splitFlaps->create(
            0,
            std::make_unique<OutputShiftRegister>(i, manager, hw),
            std::make_unique<InputMux<muxtype>>(mux, i),
            MOTOR,
            " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:.-?!"
        );
    }
    splitFlaps->done();
#endif
#ifndef OVERRIDE_JSON
    splitFlaps = Creator::splitflap(FILE);
    int MOTORS = splitFlaps->size();
#endif

    std::shared_ptr<DisplayMessage> msg = std::make_shared<DisplayMessage>("", std::string(MOTORS, ' '), 0, 30);
    splitFlaps->display(0, msg);
    splitFlaps->flip();

    //Calibrate
    splitFlaps->calibrate(tick);

    #ifdef TEST_ENABLE
    //test calibration settings without the sceduler
    sleep_ms(5000);
    std::string calLetters = " ZEKR?0384";
    for (int i = 0; i < 10; i++) {
        msg->text= std::string(calLetters[i], MOTORS);
        splitFlaps->display(0,msg);
        splitFlaps->tick(tick);
        sleep_ms(60*1000);
    }
    //Test scrolling
    //Set Mode to scrolling
    msg->cmd="S";
    //Set the text
    msg->text = "WELCOME TO THE SPLITFLAP DISPLAY!  THIS IS A VERY LONG MESSAGE THAT WILL BE DELETED SOON AS PRIORITY IS 0";
    splitFlaps->display(0, msg);
    for(int i=0; i<5*60*60*2; i++){
        //Tick the conductor to posibly update things
        splitFlaps->tick(tick);
        sleep_ms(500);
    }


    //Test priorities and scheduler
    //Create clock that displays hh:mm XM with priority 1 that lasts 60 seconds
    std::shared_ptr<DisplayMessage> clock = std::make_shared<DisplayMessage>("^", "{:%h:%m %p}", 1, 60);
    //Schedule updates every minute at second 0
    splitFlaps->sceduleDisplay(0, msg, "0 * * * * *");
    int intrupt = 5*60*60*2;
    for(int i=0; i<10*60*60*2; i++){
        if(i == intrupt){
            msg->text="BREAKING NEWS!";
            splitFlaps->display(0, msg);
        }
        //Tick the conductor to posibly update things
        splitFlaps->tick(tick);
        sleep_ms(500);
    }
    #endif
    multicore_launch_core1(loopServer);
    //Keep libcron on the same core
    loopFlap();
    return 1;
};

void loopFlap(){
    uint32_t tick=0;
    while(true){
        //Tick the conductor to posibly update things
        splitFlaps->mutex_enter_blocking();
        splitFlaps->tick(tick);
        splitFlaps->mutex_exit();
        sleep_ms(100);
    }
}

std::unique_ptr<MqttManager> mqtt;
void loopServer(){
#ifdef OVERRIDE_JSON
    Wifi::connect(SSID, PASS);
    mqtt = std::make_unique<MqttManager>(splitFlaps.get());
    ip_addr_t ip;
    IP4_ADDR(&ip, 192, 168, 1, 50);
    mqtt->start_mqtt(&ip, "SplitFlap", "home/splitflap/text");
#else
    mqtt = Creator::mqtt(splitFlaps.get(), FILE);
#endif
}
