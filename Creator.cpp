#ifndef CREATOR_H
#define CREATOR_H
#include <fstream>
#include <cstdint>
#include <memory>
#include <string>
#include <map>
#include <cmath>
#include <nlohmann/json.hpp>
#include "Interpreter.cpp"
#include "ShiftRegister.cpp"
#include "SplitFlap.cpp"
#include "Output.h"
#include "Input.h"
#include "MqttManager.cpp"
using json = nlohmann::json;

class Creator{
public:
    /**
     * Connects to Wifi and mqtt
     */
    static std::unique_ptr<MqttManager> mqtt(SplitFlaps* splitFlaps, std::string FILE = "/config.json"){

        std::unique_ptr<MqttManager> mqtt = std::make_unique<MqttManager>(splitFlaps);
        std::ifstream f(FILE);
        json data = json::parse(f);
        //WIFI

        Wifi::connect(
            data["WIFI"].value("SSID", "No SSID"),
            data["WIFI"].value("Pass", "")
        );

        std::vector<int> ips = std::vector<int>();
        for(auto& [index, value] : data["MQTT"]["IP"].items()){
            ips.push_back((int)value);
        }
        ip_addr_t ip;
        IP4_ADDR(&ip, ips[0], ips[1], ips[2], ips[3]);
        std::string ID = data["MQTT"].value("ID", "SplitFlap");
        std::vector<std::string> topic;
        for(auto& [index, value] : data["MQTT"]["Topic"].items()){
            topic.push_back((std::string)value);
        }
        if(topic.empty())topic.push_back("home/splitflap/text");
        mqtt->start_mqtt(&ip, ID, topic);
        return mqtt;
    }
    /**
     * Reads the config file and sets up the splitflaps
     */
    static std::unique_ptr<SplitFlaps> splitflap(std::string FILE = "/config.json"){
        std::shared_ptr<Conductor> conductor = std::make_shared<Conductor>();
        std::ifstream f(FILE);
        json data = json::parse(f);
        std::map<std::string, std::unique_ptr<Output>> output;
        for(auto& [index, value] : data["Output"].items()){
            if(value.value("Type", "")=="Shift"){
                int count=0;
                std::string motorStr="";
                //Calculate SizeBits
                for(auto& [name, value] : data["SplitFlap"].items()){
                    for (auto& [__, value2] : value.items()){
                        if(value2.value("Output", "")==(std::string)index){
                            //Grab the first motor string
                            if(count==0)motorStr=value2.value("Motor", "");
                            count+=value2.value("Count", 1);
                        }
                    }
                }
                //Grab Motor Coils
                //Assumes the first motor is the same for all of them
                int coils = 4;
                for(auto& [index, value] : data["Motor"].items()){
                    if((std::string)index==motorStr){
                        coils = value.value("Coils", 4);
                        break;
                    }
                }

                std::shared_ptr<Hardware> hw = std::make_shared<Hardware>();
                std::shared_ptr<ShiftRegister<uint32_t>> reg = std::make_shared<ShiftRegister<uint32_t>>(
                    value.value("Data", 0),
                    value.value("Clock", 0),
                    value.value("Latch", 0),
                    value.value("OE", 0),
                    (int)count,
                    coils
                );
                output.insert({
                    index,
                    std::make_unique<OutputShiftRegister<uint32_t>>(0, reg, hw)
                });
            }
            else if(value.value("Type", "")=="Pin"){
                std::vector<int> v = std::vector<int>();
                for(auto& [index, value] : data["Output"].items()){
                    v.push_back(value);
                }
                output.insert({
                    index,
                    std::make_unique<OutputPin>(v)
                });
            }
            //Else skip
        }

        std::map<std::string, std::unique_ptr<Input>> input;
        for(auto& [index, value] : data["Input"].items()){
            if(value.value("Type", "")=="Mux"){
                std::vector<int> sel;
                for(auto& [index2, value2] : data["Select"].items()){
                    sel.push_back(value2);
                }
                std::shared_ptr<Mux<uint32_t>> mux = std::make_unique<Mux<uint32_t>>(value.value("Input", 0), sel);

                input.insert({
                    value,
                    std::make_unique<InputMux<uint32_t>>(mux, 0)
                });
            }
            else if(value.value("Type", "")=="Pin"){
                input.insert({
                    index,
                    std::make_unique<InputPin>((int)data.value("Input", 0))
                });
            }
        }

        std::map<std::string, std::shared_ptr<StepperMotorType>> motors;
        for(auto& [index, value] : data["Motor"].items()){
            std::vector<uint8_t> seq;
            for(auto& [index2, value2] : data["StepSequence"].items()){
                seq.push_back(value2);
            }
            motors.insert({
                (std::string)index,
                std::make_shared<StepperMotorType>(
                    value.value("TimeoutS", 2),
                    value.value("DelayUs", 2000),
                    value.value("Coils", 4),
                    value.value("Steps", 2038),
                    seq
                )
            });
        }
        std::unique_ptr<SplitFlaps> container = std::make_unique<SplitFlaps>(conductor);
        int s = 0;
        for(auto& [name, value] : data["SplitFlap"].items()){
            container->newSection();

            for(auto& [index, value] : data.items()){
                std::shared_ptr<StepperMotorType> motorTemplate = motors.at(
                    (std::string)value.value("Motor", "28BYJ48_42")
                );
                //Template object will be deleted
                Output* outTemplate = output.at(
                     (std::string) value.value("Output", "Shift0")
                ).get();
                //Template object will be deleted
                Input* inTemplate = input.at(
                    (std::string) value.value("Input", "Mux0")
                ).get();
                //Let the compiler deal with the many varables
                int count = value.value("Count", 0);
                int ox = value.value("OutputIndexStart", 0);
                int ix = value.value("InputIndexStart", 0);
                int id = value.value("IndexStart", 0);

                std::vector<int> cal = std::vector<int>();
                if(data.contains("Calibration"))
                    for(auto& [__, value] : data["Calibration"].items()){
                        cal.push_back(value);
                    }
                else cal.push_back(0);
                std::vector<std::string> lett = std::vector<std::string>();
                if(data.contains("Letters"))
                    for(auto& [__, value] : data["Letters"].items()){
                        lett.push_back(value);
                    }
                else lett.push_back(" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:.-?!");
                for(int i=0; i<count; i++){
                    std::unique_ptr<Output> out = outTemplate->clone();
                    out->setIndex(ox);

                    std::unique_ptr<Input> in = inTemplate->clone();
                    in->setIndex(ix);
                    container->add(s, std::make_unique<Flap>(
                        std::make_unique<StepperMotor>(std::move(out), motorTemplate),
                        std::move(in),
                        value.value("Flaps", 45),
                        value.value("Dir", 1),
                        i,
                        lett[i%lett.size()],
                        cal[i%cal.size()]
                    ));
                    ox++; ix++; id++;
                }
            }
            s++;
        }
        container->done();
        return container;
    }
};

#endif
