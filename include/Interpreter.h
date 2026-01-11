#ifndef INTERPRETER_H
#define INTERPRETER_H
#include <cstdint>
#include <string>
#include "DisplayMessage.h"
#include <nlohmann/json.hpp>
#include <chrono>
using json = nlohmann::json;

class Interpreter{
public:
    static json decode(const std::string& JSON);
    static std::shared_ptr<DisplayMessage> getMsg(json &mesage);

    static std::string getCron(json &mesage);

    static std::string getLetters(json &mesage);
    static uint8_t getMotor(json &mesage);
    static uint8_t getSection(json &mesage);
};

#endif