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
#include "flap.cpp"
#include "output.cpp"
#include "stdlib.h"
#include "Conductor.h"
#include "DisplayArbiter.h"

#ifndef SPLIT_FLAP_H
#define SPLIT_FLAP_H


/*
 * This class holds the needed components to display the message
 * It is used by all abstractions to display the message
 */
struct DisplayMessage{
    //The text to display
    std::string text;
    //The command that alters the message
    std::string cmd;
    //priority of the message higher is more priority
    uint8_t priority;
    //Speed up the search assuming that all alfanumerics are valid
    bool assumeAlfaNumeric = true;
    //Do not save this to the priority queue
    bool disposable = false;
    //Duration in seconds to display the message
    uint32_t durationS;
    //When to discard the message
    std::chrono::system_clock::time_point staleAt;
    //Split flap it belongs to
    SplitFlapSection* splitFlap;
    //Function to be called by the display arbiter
    std::function<void(std::shared_ptr<DisplayMessage>)> function;

    /*
     * Clones the message so it can be used in parts
     */
    std::shared_ptr<DisplayMessage> clone(){
        std::shared_ptr<DisplayMessage> clone = std::make_shared<DisplayMessage>(cmd, text, priority, durationS, disposable, staleAt);

        return clone;
    }

    // Overload the less than operator for max-heap behavior
    bool operator<(std::shared_ptr<DisplayMessage> other) const {
        return priority < other->priority; // Elements with higher priority value are greater
    }

    // Overload the le than operator
    bool operator<=(std::shared_ptr<DisplayMessage> other) const {
        return priority <= other->priority;
    }

    // Overload the ge than operator
    bool operator>=(std::shared_ptr<DisplayMessage> other) const {
        return priority >= other->priority;
    }
    // Overload the greater than operator
    bool operator>(std::shared_ptr<DisplayMessage> other) const {
        return priority > other->priority;
    }

    /*
     * Creates a new display message
     */
    DisplayMessage(
        std::string cmd_, std::string text_,
        uint8_t priority_, uint32_t durationS_,
        bool disposable_ = false,
        std::chrono::system_clock::time_point staleAt_ = std::chrono::system_clock::now())
    :
        cmd(cmd_), text(text_),
        priority(priority_), durationS(durationS_),
        disposable(disposable_),
        staleAt(staleAt_){};
};

/*
 * This represents and controls section on the splitflap
 * Thanks to this abstraction it can:
 * * Scedule messages
 * * Display messages based on priority and display messages later if they are not priority
 * * If the mesage is too long it will shift the message out
 * * Can format the message with the time or date
 * * Able to format left center right or auto if not all flaps have the same characters
 */
class SplitFlapSection{

private:
    int size;
    std::shared_ptr<Conductor> conductor;
    std::shared_ptr<DisplayArbiter> arbiter;
    std::vector<std::unique_ptr<Flap>> flaps;

    /*
     * Directly displays the message to the abstraction of the flaps
     */
    void directDisplay(std::shared_ptr<DisplayMessage> msg){
        for(size_t i = 0; i < msg->text.length() && i<msg->text.length(); i++){
            flaps[i]->queueLetter(msg->text[i]);
        }
    }

    /*
     * Tries to auto fit the string to a valid set of motors
     * Returns the number of leading spaces, -1 if not able to do so
     */
    int autoFit(std::shared_ptr<DisplayMessage> msg, int alignment = 0){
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
    }

    /*
     * Formats the string
     * WARNING the string passed may be changed
     */
    void format(std::string& str){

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
    }

    void postDisplay(std::shared_ptr<DisplayMessage> msg){
        arbiter->postMessage(msg);
    }

    int alignment(std::shared_ptr<DisplayMessage> msg){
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
    }

public:
    /*
     * Displays the message now, should only be called from DisplayArbiter::postMessage(DisplayMessage* incoming)
     */
    void displayNow(std::shared_ptr<DisplayMessage> msg){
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
    }

    SplitFlapSection(std::shared_ptr<Conductor> conductor_){
        conductor = conductor_;
        arbiter = std::make_shared<DisplayArbiter>(this);
    }

    void create(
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
    }

    void add(std::unique_ptr<Flap> flap){
        flaps.push_back(std::move(flap));
    }

    std::vector<Flap*> getFlaps(){
        std::vector<Flap*> f(flaps.size());
        for(int i=0;i<flaps.size(); i++){
            f.push_back(flaps.at(i).get());
        }
        return f;
    }

    void calibrate(uint32_t tick = 0){
        Flap::flip(getFlaps(), tick, true);
    }

    int getSize(){
        return size;
    }

    void flip(uint32_t tick = 0){
        Flap::flip(getFlaps(), tick);
    }

    /*
     * Displays the message if it has a higher priority than the current message
     * If there is too much text the text will be shifted in with the Conductor
     * WARNING Does not bind msg->splitFlap=this;
     */
    void display(std::shared_ptr<DisplayMessage> msg){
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
    }

    /*
     * Scedules the message for later
     * WARNING Does not bind msg->splitFlap=this;
     */
    void sceduleDisplay(std::shared_ptr<DisplayMessage> msg, std::string cronStr){
        //Schedule the message
        conductor->schedule(cronStr, [&msg](const libcron::TaskInformation&)->void{
            //When called pass to dispaly
            msg->splitFlap->display(msg);
        });
    }

    /*
     * Is the split flap fliping?
     */
    bool isFlipping(){
        for(int i=0; i<flaps.size(); i++){
            if(flaps[i]->isRotating())return true;
        }
        return false;
    }

    /*
     * Are there pending changes to the display?
     */
    bool pendingChanges(){

        for(int i=0; i<flaps.size(); i++){
            if(!flaps[i]->isSameLetter())return true;
        }
        return false;
    }
};



/*
 * A collection of SplitFlaps that flip in paralell
 * This makes it easy to have parts of the SplitFlap that are treated as indipendent parts
 * Also, it does not care how the motors are connected with the Input / Output abstraction
 * Usefull for multi line split flaps
 */
class SplitFlaps{
private:
    std::vector<std::unique_ptr<SplitFlapSection>> splitFlap;
    std::vector<Flap*> flaps; //Borrowed pointers
    std::shared_ptr<Conductor> conductor;
    mutex_t mutex;

public:
    /*
     * Creates a new splitflaps
     */
    SplitFlaps(std::shared_ptr<Conductor> conductor_):conductor(conductor_){
        mutex_init(&mutex);
    }

    /*
     * Locks the mutex to prevent multi threaded issues
     */
    void mutex_enter_blocking(){
        ::mutex_enter_blocking(&mutex);
    }

    /*
     * Unlockes the mutex
     */
    void mutex_exit(){
        ::mutex_exit(&mutex);
    }

    /*
     * Creates a new split flap section
     */
    void newSection(){
        splitFlap.push_back(std::make_unique<SplitFlapSection>(conductor));
    }

    /*
     * Creates a new flap for the split flap at index
     */
    void create(int index, std::unique_ptr<Output> output, std::unique_ptr<Input> input, std::shared_ptr<StepperMotorType> type, std::string l, int numFlaps = 45){
        splitFlap[index]->create(std::move(output), std::move(input), type, l, numFlaps);
    }

    /*
     * Adds a new flap to the split falp at the given index
     */
    void add(int index, std::unique_ptr<Flap> flap){
        splitFlap[index]->add(std::move(flap));
    }


    /*
     * Returns a pointer to the split flap section at the given index
     */
    SplitFlapSection* getSplitFlap(int index){
        return splitFlap[index].get();
    }

    /*
     * Gets the flap for the given split flap at the index and the flap at jindex
     */
    Flap* getFlap(int index, int jindex){
        return splitFlap[index]->getFlaps().at(jindex);
    }

    /*
     * Returns all flaps of the given split flap at the index
     */
    std::vector<Flap*> getFlaps(int index){
        return splitFlap.at(index)->getFlaps();
    }

    /*
     * Sends the msg object to the split flap display manager and
     * displays the given message if it has a higher priotity than any queued
     */
    void display(int index, std::shared_ptr<DisplayMessage> msg){
        msg->splitFlap = splitFlap[index].get();
        splitFlap[index]->display(msg);
    }

    /*
     * Sends the msg objects to the split flap dispaly managers
     */
    void display(std::vector<std::shared_ptr<DisplayMessage>> msges){
        for (int i; i<splitFlap.size() && i<msges.size(); i++) {
            display(i, msges[i]);
        }
    }

    /*
     * Scedules the message for later
     */
    void sceduleDisplay(int index, std::shared_ptr<DisplayMessage> msg, std::string cronStr){
        msg->splitFlap = splitFlap[index].get();
        splitFlap[index]->sceduleDisplay(msg, cronStr);
    }

    /*
     * Callibrates the splitflaps all at once
     * Should be called before displaying any characters
     */
    uint32_t calibrate(uint32_t tick = 0){
        Flap::flip(flaps, tick, true, true);
        sleep_ms(6000);
        return Flap::flip(flaps, tick, true, false);
    }

    /*
     * Direct way to flit the split flaps
     * Inteded to be called indirectly though abstraction
     */
    uint32_t flip(uint32_t tick = 0){
        return Flap::flip(flaps, tick);
    }

    /*
     * Ticks the conductor and may update the display if there are pending changes
     * Blocks until the flipping is done
     */
    uint32_t tick(uint32_t tick = 0){
        conductor->tick();
        //Change detector
        if(pendingChanges() && !isFlipping()){
            flip(++tick);
        }
        return tick;
    }

    /*
     * Call this when you are done changing the internal structure
     * Sets the flaps to be checked
     */
    void done(){
        flaps.clear();
        for (int i; i<splitFlap.size(); i++) {
            auto flap_ = splitFlap[i]->getFlaps();
            flaps.insert(flaps.end(), flap_.begin(), flap_.end());
        }
    }

    /*
     * Checks if any of the flaps are rotating
     */
    bool isFlipping(){
        for(int i=0; i<flaps.size(); i++){
            if(flaps[i]->isRotating())return true;
        }
        return false;
    }

    /*
     * Checks if there are pending changes that need to be commited to the display
     */
    bool pendingChanges(){
        for(int i=0; i<flaps.size(); i++){
            if(!flaps[i]->isSameLetter())return true;
        }
        return false;
    }

    /*
     * Returns the ammount of flaps in the split flap
     */
    int size(){
        return flaps.size();
    }

    /*
     * Returns the ammount of SplitFlapSection's
     */
    int sections(){
        return splitFlap.size();
    }
};

/*
struct Container{
    int start;
    int end;
    int shiftAmnt;
    std::string str;
};

template<typename MOTOR_TYPE = StepperMotor28BYJ48>
class SplitFlapQueue: SplitFlap<MOTOR_TYPE>{
    std::vector<int> breaks; //Breaks before this flap, meaning this flap is on a new line


    std::vector<Container> split(std::vector<std::string>& strs){
        int start = 0;
        int end = breaks[0]-1;
        std::vector<Container> container;
        for(int i=0; i<strs.size();){
            Container con;
            con.str=strs[i];
            con.start=start;
            con.end=end;
            bool S = strs[i].starts_with(ESCAPE+"S");
            if(strs[i].starts_with(ESCAPE+"Q")){
                con.shiftAmnt=end-start;
                strs[i].erase(0, ESCAPE.length()+1);
            }
            else if(S){
                con.shiftAmnt=1;
                if(S)strs[i].erase(0, ESCAPE.length()+1);
            }


            container.push_back(con);
            i++;
            if(breaks.size()<=i)return container;
            start = breaks[i-1];
            end = breaks[i]-1;
        }
    }

    void display(std::vector<std::string> strs, bool assumeAlfaNumeric = true){
        for(int i=0; i<strs.size(); i++){
            SplitFlap<MOTOR_TYPE>::format(strs[i]);
        }
        std::vector<Container> container = split(strs);

        while(!std::all_of(container.begin(), container.end(), [](Container x){
            return x.str.empty();
        })){
            for(int i=0; i<container.size(); i++){
                if(container[i].str.empty())continue;
                //Display the chars
                SplitFlap<MOTOR_TYPE>::display(container[i].str, container[i].start, container[i].end, assumeAlfaNumeric);
                //Remove the shown letters or just one
                container[i].str.erase(0, container[i].shiftAmnt);
            }
            SplitFlap<MOTOR_TYPE>::flip();
            sleep(10000);
        }

    }
}
*/



#endif
