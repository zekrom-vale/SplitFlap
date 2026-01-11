#include <cstdint>
#include <string>
#include "DisplayMessage.h"
#include <nlohmann/json.hpp>
#include <chrono>
#include "Interpreter.h"
using json = nlohmann::json;

json Interpreter::decode(const std::string& JSON){
    return json::parse(JSON);
};
std::shared_ptr<DisplayMessage> Interpreter::getMsg(json &mesage){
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

std::string Interpreter::getCron(json &mesage){
    return mesage.value("cron", "");
};

std::string Interpreter::getLetters(json &mesage){
    return mesage.value("letters", "");
};
uint8_t Interpreter::getMotor(json &mesage){
    return mesage.value("motor", (uint8_t)0);
};
uint8_t Interpreter::getSection(json &mesage){
    return mesage.value("section", (uint8_t)UINT8_MAX);
};
