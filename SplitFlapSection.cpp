#include <cstdint>
#include <ctime>
#include <string>
#include <format>
#include <chrono>
#include <cstdlib>
#include <vector>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <ctime>
#include <memory>
#include "pico/time.h"
#include "pico/mutex.h"
#include "Flap.h"
#include "Output.h"
#include "stdlib.h"
#include "Conductor.h"
#include "DisplayArbiter.h"
#include "SplitFlapSection.h"
#include "DisplayMessage.h"
/*
 * This represents and controls section on the splitflap
 * Thanks to this abstraction it can:
 * * Scedule messages
 * * Display messages based on priority and display messages later if they are not priority
 * * If the mesage is too long it will shift the message out
 * * Can format the message with the time or date
 * * Able to format left center right or auto if not all flaps have the same characters
 */
/*
* Directly displays the message to the abstraction of the flaps
*/
void SplitFlapSection::directDisplay(std::shared_ptr<DisplayMessage> msg){
    for(size_t i = 0; i < msg->text.length() && i<msg->text.length(); i++){
        flaps[i]->queueLetter(msg->text[i]);
    }
};

/*
    * Tries to auto fit the string to a valid set of motors
    * Returns the number of leading spaces, -1 if not able to do so
    */
int SplitFlapSection::autoFit(std::shared_ptr<DisplayMessage> msg, int alignment = 0){
    int width = msg->text.length();

    std::vector<int> valids(size);
    std::string str = msg->text;
    //"xxxx" size-str.length() := 4
    //"xxxxoooo" i = 0
    //"oxxxxooo" i = 1
    //"ooxxxxoo" i = 2
    //"oooxxxxo" i = 3
    //"ooooxxxx" i = 4

    //str will be mangled
    int L = str.length();
    //Perfect center assuming no invalid places
    int target = (size-L)/2;

    //For as long as we can add more leading_spaces
    for(int i=0; i<=width-L; i++){
        //Check if it fits
        bool valid = true;
        //Check from the start flap to the end flap
        for(int s=0; s<str.length() && s<size; s++){
            //Check if not valid
            if(!flaps[s]->letter.contains(&str[s])){
                valid = false;
                break;
            };
        }
        //Align to Left is the first valid fit
        if(alignment == -1) return i;
        //Add to valid list if valid
        if(valid) valids.push_back(i);
        //Align to Center is not getting better past i>target
        if(alignment==0 && i>target)break;

        //Add the space for the next loop
        str = " " + str;
    }
    //nothing found return -1
    if(valids.empty())return -1;
    //Align to Right
    if(alignment == 1) return *valids.end();

    //Align to center
    // Find the first element that is not less than the target value
    auto it = std::lower_bound(valids.begin(), valids.end(), target);

    // If 'it' is the first element, the closest is 'it'
    if (it == valids.begin())return *it;
    // If 'it' is past the end, the closest is the last element
    if (it == valids.end())return *std::prev(it);

    // Otherwise, compare the element at 'it' with the element just before 'it'
    auto it_prev = std::prev(it);
    //Check if the delta of the privious is greater thant the next
    if (std::abs(target - *it_prev) < std::abs(target - *it))return *it_prev;
    else return *it;
};

/*
* Formats the string
* WARNING the string passed may be changed
*/
void SplitFlapSection::format(std::string& str){

    size_t start = str.find("{");
    size_t end = str.find("}");
    bool found =
        start!=std::string::npos &&
        end!=std::string::npos &&
        str.substr(start, end-start).contains("%");
    //TODO fix error throwing
    if(found){
        auto now = std::chrono::system_clock::now();
        auto local = std::chrono::current_zone()->to_local(now);
        str = std::vformat(str, std::make_format_args(local));
    }
};

void SplitFlapSection::postDisplay(std::shared_ptr<DisplayMessage> msg){
    arbiter->postMessage(msg);
};

int SplitFlapSection::alignment(std::shared_ptr<DisplayMessage> msg){
    if(msg->cmd.contains("^")){
        return 0;
    }
    else if(msg->cmd.contains("<")){
        return -1;
    }
    else if(msg->cmd.contains(">")){
        return 1;
    }
    return 0;
};

/*
* Displays the message now, should only be called from DisplayArbiter::postMessage(DisplayMessage* incoming)
*/
void SplitFlapSection::displayNow(std::shared_ptr<DisplayMessage> msg){
    //Format the text with the time if it has it
    format(msg->text);
    int width = msg->text.length();

    //FORMAT AUTO
    int leading_spaces = autoFit(msg, alignment(msg));
    int trailing_spaces = width - leading_spaces - msg->text.size();
    if(leading_spaces >= 0 && trailing_spaces >= 0){
        msg->text =
            std::string(leading_spaces, ' ') +
            msg->text +
            std::string(trailing_spaces, ' ');
        directDisplay(msg);
        return;
    }
    //Fllback to default code
    //FORMAT BASIC
    //Right

    switch (alignment(msg)) {
        case 0:
        default:
            msg->text = std::format("{:^{}}", msg->text, width);
            break;
        case -1:
            msg->text = std::format("{:<{}}", msg->text, width);
            break;
        case 1:
            msg->text = std::format("{:>{}}", msg->text, width);
            break;
    }
    directDisplay(msg);
};

SplitFlapSection::SplitFlapSection(std::shared_ptr<Conductor> conductor_){
    conductor = conductor_;
    arbiter = std::make_shared<DisplayArbiter>(this);
};

void SplitFlapSection::create(
    std::unique_ptr<Output> output,
    std::unique_ptr<Input> input,
    std::shared_ptr<StepperMotorType> type,
    std::string l,
    int numFlaps = 45
){
    int i=flaps.size()+1;
    std::unique_ptr<StepperMotor> motor= std::make_unique<StepperMotor>(std::move(output), type);
    flaps.push_back(
        std::make_unique<Flap>(
            std::move(motor),
                    std::move(input),
                    i, l, numFlaps
            )
    );
    //home stepper after startup
    //Set blank
    (*flaps.end())->queuePosition(0);
};

void SplitFlapSection::add(std::unique_ptr<Flap> flap){
    flaps.push_back(std::move(flap));
};

std::vector<Flap*> SplitFlapSection::getFlaps(){
    std::vector<Flap*> f(flaps.size());
    for(int i=0;i<flaps.size(); i++){
        f.push_back(flaps.at(i).get());
    }
    return f;
};

void SplitFlapSection::calibrate(uint32_t tick = 0){
    Flap::flip(getFlaps(), tick, true);
};

int SplitFlapSection::getSize(){
    return size;
};

void SplitFlapSection::flip(uint32_t tick = 0){
    Flap::flip(getFlaps(), tick);
};

/*
* Displays the message if it has a higher priority than the current message
* If there is too much text the text will be shifted in with the Conductor
* WARNING Does not bind msg->splitFlap=this;
*/
void SplitFlapSection::display(std::shared_ptr<DisplayMessage> msg){
    //Prepare the funtiuon for later use
    msg->function=[](std::shared_ptr<DisplayMessage> msg){
        //Logic for later execution

        //Calulate how much to shift
        int shiftAmnt = 0;
        if(msg->cmd.contains("Q")){
            shiftAmnt=msg->splitFlap->getSize();
        }
        else if(msg->cmd.contains("S") || msg->text.size()>msg->splitFlap->getSize()){
            shiftAmnt=1;
        }
        //0123 erase 2
        //23
        //BLANK
        //If shiftAmnt is not zero and text length is more
        if(shiftAmnt!=0 && msg->text.length()>shiftAmnt){
            //Remove the shown letters or just one
            msg->text.erase(0, shiftAmnt);

            //Scedule the next display
            msg->splitFlap->conductor->schedule(msg->durationS, [&msg](){
                msg->splitFlap->display(msg);
            });
        }
    };
    //Now display the message
    postDisplay(msg);
};

/*
* Scedules the message for later
* WARNING Does not bind msg->splitFlap=this;
*/
void SplitFlapSection::sceduleDisplay(std::shared_ptr<DisplayMessage> msg, std::string cronStr){
    //Schedule the message
    conductor->schedule(cronStr, [&msg](const libcron::TaskInformation&)->void{
        //When called pass to dispaly
        msg->splitFlap->display(msg);
    });
};

/*
* Is the split flap fliping?
*/
bool SplitFlapSection::isFlipping(){
    for(int i=0; i<flaps.size(); i++){
        if(flaps[i]->isRotating())return true;
    }
    return false;
};

/*
* Are there pending changes to the display?
*/
bool SplitFlapSection::pendingChanges(){

    for(int i=0; i<flaps.size(); i++){
        if(!flaps[i]->isSameLetter())return true;
    }
    return false;
};