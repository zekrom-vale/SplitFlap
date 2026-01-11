#ifndef CREATOR_H
#define CREATOR_H
#include <fstream>
#include <cstdint>
#include <memory>
#include <string>
#include <map>
#include <cmath>
#include <nlohmann/json.hpp>
#include "Interpreter.h"
#include "ShiftRegister.h"
#include "SplitFlaps.h"
#include "SplitFlapSection.h"
#include "DisplayMessage.h"
#include "Output.h"
#include "Input.h"
#include "MqttManager.h"
using json = nlohmann::json;


class Creator{
public:
    /**
     * Connects to Wifi and mqtt
     */
    static std::unique_ptr<MqttManager> mqtt(SplitFlaps* splitFlaps, std::string FILE = "/config.json");
    /**
     * Reads the config file and sets up the splitflaps
     */
    static std::unique_ptr<SplitFlaps> splitflap(std::string FILE = "/config.json");
};
#endif