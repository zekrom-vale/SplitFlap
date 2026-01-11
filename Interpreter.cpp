#ifndef INTERPRETER_H
#define INTERPRETER_H
#include <cstdint>
#include <string>
#include "SplitFlap.cpp"
#include <nlohmann/json.hpp>
#include <chrono>
using json = nlohmann::json;

class Interpreter{
public:
    static json decode(const std::string& JSON){
        return json::parse(JSON);
    }
    static std::shared_ptr<DisplayMessage> getMsg(json &mesage){
        std::chrono::seconds staleDelay(mesage.value("staleAt", (uint32_t)60*60*24*31));
        return std::make_shared<DisplayMessage>(
            mesage.value("cmd", ""),
            mesage.value("text", ""),
            mesage.value("priority", (uint8_t)0),
            mesage.value("durationS", (uint32_t)60*5),
            mesage.value("disposable", false),
            std::chrono::system_clock::now()+staleDelay
        );
    };

    static std::string getCron(json &mesage){
        return mesage.value("cron", "");
    }

    static std::string getLetters(json &mesage){
        return mesage.value("letters", "");
    }
    static uint8_t getMotor(json &mesage){
        return mesage.value("motor", (uint8_t)0);
    }
    static uint8_t getSection(json &mesage){
        return mesage.value("section", (uint8_t)UINT8_MAX);
    }
};

#endif
