// flap.cpp
//#define SERIAL_ENABLE // uncomment for serial debug communication

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "StepperMotor.cpp"
#include "Output.h"
#include "Input.h"
#include  <cstdlib>
#include <chrono>
#include <memory>

#include "stdlib.h"
#include "pico/time.h"
#define MICROS to_us_since_boot(get_absolute_time())

#ifndef FLAP_H
#define FLAP_H
class Flap;

struct timeWrapper{
  Flap* flap;
  std::chrono::system_clock::time_point time;
  timeWrapper(Flap* flap_, std::chrono::system_clock::time_point time_):
    flap(flap_), time(time_){};
};

//Does not manage the letter defs
class Flap{
private:
  bool timeout;
  bool calibration;
  bool currentlyrotating = false;
  bool hiatusFlag = false;
  const uint8_t AMOUNTFLAPS;
  uint8_t displayedLetter=UINT8_MAX; //currently shown letter //WARNING 254 max flaps
  uint8_t desiredLetter=0; //letter to be shown
  uint8_t calOffset;       //Offset for calibration in steps
  uint8_t hiatus = 0;
  const int_fast8_t ROTATIONDIRECTION; //-1 for reverse direction
  const uint8_t OVERHEATINGTIMEOUT; //timeout in seconds to avoid overheating of stepper. After starting rotation, the counter will start. Stepper won't move again until timeout is passed
  uint16_t hiatusA = 0;
  uint16_t hiatusB = 0;
  uint16_t guess = 1;
  uint16_t I; //Index for itteration
  const uint16_t index;
  int stepperSpeed=10; //current speed of stepper, value only for first homing


  float missedSteps=0; //cummulate steps <1, to compensate via additional step when reaching >1
  std::chrono::system_clock::time_point lastRotation;
  const std::unique_ptr<Input> hall;
  const std::unique_ptr<StepperMotor> MOTOR;


public:
  std::string letter;

  /**
  * Main constru
  / /Send the data to the sh*ift ShiftRegisters NOW
  manager->updateOutputs();ctor
  */
  Flap(
    std::unique_ptr<StepperMotor> motor,
    std::unique_ptr<Input> h,
    const int flaps,
    const int dir,
    const int idx,
    std::string l,
    int cal=0
  ) :
  hall(std::move(h)),
  AMOUNTFLAPS(flaps),
  ROTATIONDIRECTION(dir),
  MOTOR(std::move(motor)),
  OVERHEATINGTIMEOUT(2),
  calOffset(cal),
  index(idx),
  letter(l){
  }

  Flap(
    std::unique_ptr<StepperMotor> manager, std::unique_ptr<Input> h, const int idx, std::string l, int flaps=45, int cal=0):
    Flap(std::move(manager), std::move(h), flaps, -1, idx, l, cal){
  }

  /**
  * Queue the letter for later use
  */
  void queueLetter(char lett){
    //Find the letter position, this is the flap
    size_t pos = letter.find(lett);
    //If not found
    if(pos == std::string::npos)desiredLetter = 0;
    else desiredLetter = pos;
  }

  void queuePosition(int pos){
    desiredLetter = pos;
  }

  /**
  * Is the given letter the same as the one stored?
  */
  bool isSameLetter() const{
    return desiredLetter == displayedLetter;
  }

  int getIndex() const{
    return index;
  }

  /**
  * Sets the speed now
  */
  void setSpeed(){
    MOTOR->setSpeed(stepperSpeed);
  }

  /**
  * Queues the speed to be used later
  */
  void queueSpeed(int speed){
    stepperSpeed = speed;
  }

  /**
  * Is the servo rotating?
  */
  bool isRotating() const{
    return currentlyrotating;
  }

  /**
  * Prepares to move the servo until the hall sensor is detected.  This relyies on calibratePart() to be called later to finish the process.
  *
  */
  void calibrateStart(){ //initialCalibration is always false
    currentlyrotating = 1; //set active state to active
    //Guess that the steps needed is the amount of flaps minus the displayed letter minus 1 (for safty) all times the steps
    //If displayedLetter if more than AMOUNTFLAPS will be set to 1
    guess = (AMOUNTFLAPS - displayedLetter - 1)*MOTOR->getSteps();
    //If guess is less than or zero set to 1
    if(guess<=0)guess = 1;
    guess=guess/AMOUNTFLAPS;

    I = 0;
    setSpeed();
  }

  /**
  * Moves the servo and checks if the callibration is done.  This should be called inside a while loop (Except when rotateToLetterPart is calling it)
  *
  */
  bool calibratePart(bool hiatusCalibrate){

    //ERROR Catch to prevent overheating
    if (I > 2 * MOTOR->getSteps()) {
      //seems that there is a problem with the marker or the sensor. turn of the motor to avoid overheating.
      displayedLetter = 0;
      desiredLetter = 0;
      stopMotor();
      I = -1;
      return true;
    }

    //Read the hall sensor
    if(hall->read() == 1){
      //already in ~zero position move out a bit and do the calibration not reached yet
      if(I == 0){
        I = guess;
        MOTOR->move(ROTATIONDIRECTION * guess); //move to guess get out of range of magnet
        guess = 1;
        return false;
      }
      //Not in range of the hiatusFlag continue
      if(hiatusFlag){
        MOTOR->move(ROTATIONDIRECTION);
        I+=calOffset;
        return false;
      }

      hiatusA = I;
      //Continue to calculate hiatus if enabled
      if(hiatusCalibrate){
        hiatusFlag = true;
        MOTOR->move(ROTATIONDIRECTION);
        return false;
      }
      //Reached marker
      else {
        displayedLetter = 0;
        missedSteps = 0;
        //Go to offset position
        MOTOR->move(ROTATIONDIRECTION * (calOffset+hiatus));
        I = desiredLetter - displayedLetter;
        return true;
      }
    }
    else{
      //Not reached marker yet continue
      if(!hiatusFlag){
        MOTOR->move(ROTATIONDIRECTION * guess);
        I+=guess;
        if(guess!=1)guess = 1;
        return false;
      }
      //Out of range set hiatus
      else{
        hiatusB = I;
        displayedLetter = 1;
        missedSteps = 0;
        I = desiredLetter - displayedLetter;
        return true;
      }
    }
  }

  void startMotor(){
    MOTOR->startMotor();
  }

  void stopMotor(){
    MOTOR->stopMotor();
  }


  /**
  * Perpares to move the servo until the designated letter is shown.  This relyies on rotateToLetterPart() to be called in a while loop until done and then rotateToLetterEnd() when done.
  *
  */
  bool rotateToLetterStart(bool calibrate = false){
    lastRotation = std::chrono::system_clock::now();
    int posLetter = desiredLetter;
    if (posLetter < 0)posLetter = 0;

    //Force callibration
    if(calibrate)return true;
    else if (posLetter >= displayedLetter) {
      //go directly to next letter, get steps from current letter to target letter
      I = posLetter - displayedLetter;
      return false;
    }
    else {
      //full rotation is needed, good time for a calibration
      return true;
    }
  }

  bool isTimedOut() const{
    std::chrono::seconds t(OVERHEATINGTIMEOUT);

    return  (
      std::chrono::system_clock::now() > lastRotation + t
    );
  }

  /**
  * Moves the servo and returns true when at the designated letter.  This should be called inside a while loop.
  *
  */
  bool rotateToLetterPart(){
      float preciseStep = (float)MOTOR->getSteps() / (float)AMOUNTFLAPS;
      int roundedStep = (int)preciseStep;
      // See if the steps does not divide evenly and if it does not accumulate the decimals
      missedSteps = missedSteps + (preciseStep - (float)roundedStep);
      if (missedSteps >= 1) {
        //Add the step to the current loop
        roundedStep++;
        missedSteps--;
      }
      MOTOR->move(ROTATIONDIRECTION * roundedStep);
      I--;
      return I==0;
  }

  void setOffset(int offset){
    calOffset = offset;
  }

  /**
  * Finishes up the servo process.  stopMotor() must be called 100ms later to wait for the servo to finish rotating power off.
  *
  */
  void rotateToLetterEnd(){
    displayedLetter = desiredLetter;
    hiatus = hiatusB - hiatusA;
    hiatusFlag = false;
  }

  bool updateStep(){
    return MOTOR->updateStep();
  }

  bool isSteping() const{
    return MOTOR->isSteping();
  }

  void enable(uint32_t tick = 0){
    MOTOR->enable(tick);
  }
  void disable(uint32_t tick = 0){
    MOTOR->disable(tick);
  }
  void update(uint32_t tick = 0){
    MOTOR->update(tick);
  }

  static void update(std::vector<Flap*> flaps){
    std::vector<Output*> out;
    for(int i; i<flaps.size(); i++){
      out[i]=flaps[i]->MOTOR->output.get();
    }
  }

  static uint32_t flip(std::vector<Flap*> flaps, uint32_t tick = 0, bool calibrate = false, bool hiatusCalibrate = false){
    //Grab a random motor output to controll it
    //Enable and update does nothing for non shift regeisters


    //Enable output
    for (auto& flap:flaps)flap->enable(tick);
    tick++;

    //Holds the Flaps needed to calibrate
    std::vector<Flap*> calibrateVec(flaps.size());
    //Holds the flaps needed to rotate to the next letter
    std::vector<Flap*> toLetterVec(flaps.size());
    //Holds the flaps waiting to be disabled
    std::vector<std::unique_ptr<timeWrapper>> doneVec(flaps.size());
    bool skipped = false;

    //START
    for (auto& flap:flaps) {
      //Check if it is done or in timeout
      if(flap->isSameLetter() && !flap->isTimedOut()){
        if(flap->isTimedOut())skipped = true;
        continue;
      }
      flap->startMotor();
      //Check if it needs calFlag and start the rotation
      if(flap->rotateToLetterStart(calibrate)){
        calibrateVec.push_back(flap);
        flap->calibrateStart();
      }
      else toLetterVec.push_back(flap);
    }

    //Send the data to the shift ShiftRegisters
    for(auto& flap : calibrateVec)flap->update(tick);
    for(auto& flap : toLetterVec)flap->update(tick);
    tick++;
    while(!calibrateVec.empty() || !toLetterVec.empty()){
      //Clock
      auto now = std::chrono::system_clock::now();
      std::chrono::milliseconds later(100);
      auto later100 = now+later;
      std::erase_if(doneVec, [&now](auto& flap){
        //important to stop rotation before shutting of the motor to avoid rotation after switching off current
        //Stop after a wait period of 100ms
        if(flap->time<=now){
          flap->flap->stopMotor();
          return true;
        }
        return false;
      });
      //If the motor stepping continue steping
      for(auto flap = calibrateVec.begin(); flap != calibrateVec.end(); ){
        //If the motor stepping continue steping
        if((*flap)->isSteping())(*flap)->updateStep();

        //Check if calibrate is done
        if((*flap)->calibratePart(hiatusCalibrate)){
          (*flap)->rotateToLetterStart(calibrate);
          if((*flap)->isSameLetter()){

            //If it is add to doneVec
            //Move to state DONE
            doneVec.push_back(std::make_unique<timeWrapper>(*flap, later100));
            flap = calibrateVec.erase(flap);
            continue;
          }
          else {
            //If it is add to toLetterVec
            //Move to state TOLETTER
            toLetterVec.push_back(*flap);
            flap = calibrateVec.erase(flap);
            continue;
          }
        }
        flap++;
      }
      for(auto flap = toLetterVec.begin(); flap != toLetterVec.end(); ){
        //If the motor stepping continue steping
        if((*flap)->isSteping())(*flap)->updateStep();
        //Check if it is done
        if((*flap)->rotateToLetterPart()){
          //Finish up
          (*flap)->rotateToLetterEnd();

          //add to doneVec
          //Move to state DONE
          doneVec.push_back(std::make_unique<timeWrapper>(*flap, later100));
          flap = toLetterVec.erase(flap);
        }
        else flap++;
      }
      //Send the data to the shift ShiftRegisters
      for(auto& flap:calibrateVec)flap->update(tick);
      for(auto& flap:toLetterVec)flap->update(tick);
      for(auto& flap:doneVec)flap->flap->update(tick);
      tick++;
      sleep_ms(1);
    }
    tick++;

    //END
    while(!doneVec.empty()){
      auto now = std::chrono::system_clock::now();
      std::erase_if(doneVec, [&now](auto& flap){
        //important to stop rotation before shutting of the motor to avoid rotation after switching off current
        //Stop after a wait period of 100ms
        if(flap->time<=now){
          flap->flap->stopMotor();
          return true;
        }
        return false;
      });
      //Send the data to the shift ShiftRegisters
      for(auto& flap:flaps){
        flap->update(tick++);
      }
      sleep_ms(1);
    }
    //Disable the motors
    for(auto& flap:flaps)flap->disable(tick);

    tick++;
    //Try again for the ones timedout
    if(skipped){
      sleep_ms(300);
      return flip(flaps, tick);
    }
    return tick;
/*
    std::vector<bool> done;
    std::vector<bool> calibration;
    std::vector<std::chrono::system_clock::time_point> disable;
    bool skipped = false;
    //START
    //For all motors
    for (int i=0; i<flaps.size(); i++){

      //Only if not the same letter
      if(!done[i]){
        //Check if it needs calibration and start the rotation
        calibration[i]=flaps[i]->rotateToLetterStart(calibrate);
        flaps[i]->startMotor();
        if(calibration[i])flaps[i]->calibrateStart();
      }
    }
    //Send the data to the shift ShiftRegisters
    for (int i=0; i<flaps.size(); i++){
      flaps[i]->update(tick);
    }
    tick++;

    //MIDDLE
    //If all motors are done stop
    while(std::all_of(done.begin(), done.end(), [](bool i) { return i; })){
      // Loop for all morors
      auto now = std::chrono::system_clock::now();
      for (int i=0; i<flaps.size(); i++){
        //Skip if in timeout or done
        if(done[i] || flaps[i]->isTimedOut()){
          //important to stop rotation before shutting of the motor to avoid rotation after switching off current
          //Stop after a wait period of 100ms
          if(disable[i]<=now)flaps[i]->stopMotor();
          continue;
        }
        //If the motor stepping continue steping
        else if(flaps[i]->isSteping())flaps[i]->updateStep();
        //If in callibration continue it
        else if(calibration[i]){
          calibration[i]=flaps[i]->calibratePart(hiatusCalibrate);
        }
        //Else check if it needs to rotate to next part
        else{
          done[i] = flaps[i]->isSameLetter();
          //Changed state to done
          if(done[i]){
            //Set the disable wait
            std::chrono::milliseconds later(100);
            disable[i]=now+later;
            //Finish up
            if(flaps[i]->isRotating())flaps[i]->rotateToLetterEnd();
          }
          else flaps[i]->rotateToLetterPart();
        }
      }
      //Send the data to the shift ShiftRegisters
      for(int i=0; i<flaps.size(); i++){
        flaps[i]->update(tick);
      }
      tick++;
      sleep_ms(1);
  }

  //END
  //Disable motors as soon as posible
  for(int t=0; t<100; t++){
    sleep_ms(1);
    auto now = std::chrono::system_clock::now();
    for (int i=0; i<flaps.size(); i++) {
      if(flaps[i]->isRotating() && disable[i]<=now)flaps[i]->stopMotor();
  }
  //Send the data to the shift ShiftRegisters
  for (int i=0; i<flaps.size(); i++) {
    flaps[i]->update(tick);
  }
  tick++;
  }
  //Disable output
  for (int i=0; i<flaps.size(); i++) {
    flaps[i]->disable(tick);
  }
*/

  }
};
#endif
