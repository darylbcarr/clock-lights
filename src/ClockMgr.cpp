#include "ClockMgr.h"

void ClockMgr::begin()
{
    Oled &oled = Oled::getInstance();
    Web &web = Web::getInstance();
    ClockMgr &clock = ClockMgr::getInstance();
    TimeMgr &time = TimeMgr::getInstance();

    // setup the stepper motor pins and send to the web page
    // Serial.printf("Setting up motor pins %d,%d,%d,%d\n", )
    pinMode(clock.stepperPorts[0], OUTPUT);
    pinMode(clock.stepperPorts[1], OUTPUT);
    pinMode(clock.stepperPorts[2], OUTPUT);
    pinMode(clock.stepperPorts[3], OUTPUT);

    pinMode(HOUR_SENSE_LED, OUTPUT);
    digitalWrite(HOUR_SENSE_LED, LOW);

    // Setup the stepper timer
    clock.stepTimer = timerBegin(1, 80, true);                              // Timer 1, prescaler 80 (1 MHz), count up
    timerAttachInterrupt(clock.stepTimer, &clock.onStepTimerTrigger, true); // Attach the ISR
    timerAlarmWrite(clock.stepTimer, 1000, true);                           // interval, auto-reload, 1000=1ms
    timerAlarmDisable(clock.stepTimer);

    clock.determineMinuteSteps();

    Serial.printf("Startup. Clock time: %s\n", clock.clockTime.c_str());
    if (clock.clockTime != "0")
    {
        String sRealTime = time.formatTime(time.getHour(), time.getMinute());
        clock.lastMinute = time.getMinute();
        if (clock.clockTime != sRealTime)
        {
            Serial.printf("   Time mismatch. Real time: %s\n", sRealTime);
            rotateState = CLOCK_SET;
            clock.setClock();
        }
    }
    else if (clock.sensorBaseline == 0)
    {
        clock.getAverageSensor();
    }

    // web.ws.textAll("timezone##" + time.getTimeZonePOSIX());
}
void ClockMgr::setClock()
{
    Oled &oled = Oled::getInstance();
    Web &web = Web::getInstance();
    // Leds &leds = Leds::getInstance();
    FileMgr &fileManager = FileMgr::getInstance();
    ClockMgr &clock = ClockMgr::getInstance();
    TimeMgr &time = TimeMgr::getInstance();

    Serial.printf("Starting setClock()...");

    String sTime = time.formatTime(time.getHour(), time.getMinute());
    if (clock.clockTime == sTime)
    {
        clock.rotateState = NONE;
        return;
    }
    Serial.printf(" %s to: %s, steps: ", clock.clockTime, sTime);

    // Parse the clock time string and
    // Get the clock time total minutes past 12:00
    // Serial.println("Starting time set...");
    int iColon = clock.clockTime.indexOf(':');
    int currentClockHour = clock.clockTime.substring(0, iColon).toInt();
    int iClockMin = clockTime.substring(iColon + 1).toInt();
    int iClockTotalMinutes = currentClockHour * 60 + iClockMin;
    // Serial.printf("   Clock time: %s, Hour: %d, Minute: %d, Total Mins: %d\n", clock.clockTime, currentClockHour, iClockMin, iClockTotalMinutes);

    // Get the local time total minutes past 12:00
    int iLocalHour = time.getHour();
    int iLocalMin = time.getMinute();
    int iLocalTotalMinutes = iLocalHour * 60 + iLocalMin;
    // Serial.printf("   Real time: Hour: %d, Minute: %d, Total mins: %d\n", iLocalHour, iLocalMin, iLocalTotalMinutes);

    // Use the difference between the two total minutes to determine how many (and which direction) steps to move clock motor
    int iMinutesDifference = iLocalTotalMinutes - iClockTotalMinutes;
    int iMoveMinutes = iMinutesDifference;
    if (abs(iMinutesDifference) > 360)
        iMoveMinutes = (iMinutesDifference > 0) ? iMinutesDifference - 720 : iMinutesDifference + 720;
    int iMoveSteps = iMoveMinutes * (clock.stepsHour / 60);
    // Serial.printf("   Minute difference: %d, Move minutes: %d, Move steps: %d\n", iMinutesDifference, iMoveMinutes, iMoveSteps);
    Serial.printf("%d\n", iMoveSteps);

    String sMsg = "Local: " + time.getTime("%r") + ", Clock: " + clock.clockTime;
    fileManager.writeLog(LogCodes::CLOCKSET, sMsg);

    // Do the move and compensate for backlash if moving backwards
    clock.rotateState = ClockMgr::CLOCK_SET;
    if (iMoveSteps > 0)
    {
        rotate(iMoveSteps);
    }
    else
    {
        iMoveSteps -= 200;
        rotate(iMoveSteps);
    }
}
void ClockMgr::saveClockTime(const char *time)
{
    FileMgr &fileManager = FileMgr::getInstance();
    ClockMgr &clock = ClockMgr::getInstance();

    fileManager.fwrite(fileManager.clockTimePath, time);
}
// void ClockMgr::saveStepsHour(int steps)
// {
//     FileMgr &fileManager = FileMgr::getInstance();
//     ClockMgr &clock = ClockMgr::getInstance();
//     char buf[10];
//     sprintf(buf, "%d", clock.stepsHour);
//     fileManager.fwrite(fileManager.stepsHourPath, buf);
//     clock.determineMinuteSteps();
// }
String ClockMgr::getClockTime()
{
    FileMgr &fileManager = FileMgr::getInstance();
    ClockMgr &clock = ClockMgr::getInstance();

    // Serial.printf("Got to getClockTime...\n");
    return fileManager.fread(fileManager.clockTimePath, "0");
}
void ClockMgr::determineMinuteSteps()
{
    ClockMgr &clock = ClockMgr::getInstance();

    clock.stepsMinute = clock.stepsHour / 60;

    // if the steps/hour is not evenly divisible by 60
    //   then we need to compensate during the hour
    int remainder = clock.stepsHour % 60;
    clock.addStepsFive = (remainder >= 12) ? remainder / 12 : 0;
    clock.addStepsHour = remainder % 12;
}
void ClockMgr::moveMinute(int mins)
{
    TimeMgr &time = TimeMgr::getInstance();
    ClockMgr &clock = ClockMgr::getInstance();

    // Serial.printf("In moveMinute. mins:[%d]\n", mins);
    int iLocalHour = time.getHour();
    int iLocalMinute = time.getMinute();
    int iLocalSecond = time.getSecond();

    // Determine how many motor steps to take.
    //   The number of steps/revolution may not be evenly divisible by 60.
    //   So we divide any remainder by 12 to add every 5 minutes.
    //   Any remainder from that will be added at the hour.
    //   See the determinMinuteSteps() function.
    int iSteps = stepsMinute;
    // Add 5 minute count offset
    if ((iLocalMinute % 5) == 0)
    {
        iSteps += addStepsFive;
    }
    // Add hour count offset
    if (iLocalHour == 0)
    {
        iSteps += addStepsHour;
    }

    iSteps = iSteps * mins;

    clock.rotateState = MOVE_MINUTE;
    clock.stepCount = 0;
    clock.sensorOn = false;
    clock.sensorFineTune = true;
    clock.rotate(iSteps);
}
void IRAM_ATTR ClockMgr::onStepTimerTrigger()
{
    ClockMgr &clock = ClockMgr::getInstance();
    clock.isMotorTimerTriggered = true;
}
String ClockMgr::formatMotorPins()
{
    ClockMgr &clock = ClockMgr::getInstance();

    String sRet = "";
    for (int i = 0; i < 4; i++)
        sRet += "[" + String(stepperPorts[i]) + "] ";
    return sRet;
}
int ClockMgr::readSensor()
{
    return analogRead(HOUR_SENSE_LDR);
}
void ClockMgr::turnOnSensorLED()
{
    digitalWrite(HOUR_SENSE_LED, HIGH); // LED ON
}
void ClockMgr::turnOffSensorLED()
{
    digitalWrite(HOUR_SENSE_LED, LOW); // LED off
}
void ClockMgr::getAverageSensor()
{
    ClockMgr::rotateState = ClockMgr::GET_SENSOR_AVERAGE;
    ClockMgr::sensorTotal = 0;
    ClockMgr::rotate(5000);
}
void ClockMgr::configSensor()
{
    ClockMgr::rotateState = ClockMgr::CONFIG_SENSOR;
    ClockMgr::sensorOn = false;
    ClockMgr::sensorFineTune = false;
    ClockMgr::rotate(ClockMgr::stepsHour * 2);
    ClockMgr::sensorFinishSteps = 0;
}
void ClockMgr::configSensorStep(int steps)
{
    ClockMgr::sensorFinishSteps += steps;
    ClockMgr::rotate(steps);
}
void ClockMgr::configSensorFinish()
{
    FileMgr &file = FileMgr::getInstance();
    ClockMgr &clock = ClockMgr::getInstance();
    Web &web = Web::getInstance();
    // Serial.println("Got to configSensorFinish...");
    // store the config sensor steps
    file.archiveConfig();
    // char buf[10];
    // sprintf(buf, "%d", clock.sensorFinishSteps);
    // file.fwrite(file.sensorFinishSteps, buf);
    ClockMgr::rotateState = NONE;

    JsonDocument doc;
    doc["type"] = "sensor_config_finsh";
    String output;
    serializeJson(doc, output);
    web.ws.textAll(output);
}
void ClockMgr::checkSensorPosition(int min, int val, bool pos)
{
    ClockMgr &clock = ClockMgr::getInstance();
    FileMgr &fileManager = FileMgr::getInstance();
    MainSys &sys = MainSys::getInstance();

    // Ignore these clock modes
    if ((clock.rotateState == clock.CLOCK_SET) ||
        (clock.rotateState == clock.SYNC_CLOCK))
        return;

    // Check for clock position sensor found.
    //   The clock sensor is triggered after # (clock.sensorTrigger) sensor values
    //   above the average sensor value.
    if (!clock.sensorOn)
    {
        if (pos)
        {
            clock.sensorCountUp++;
            if (clock.sensorCountUp == clock.sensorTrigger)
            {
                clock.sensorOn = true;
                // Serial.printf("Hour sensor reached...min:[%d], sensor val:[%d]\n", min, val);
                // If we are in MOVE_MINUTE, adjust the steps to go.
                if (clock.rotateState == clock.MOVE_MINUTE)
                {
                    int iTargetWas = clock.stepperTargetSteps;
                    int iToGo = clock.stepperTargetSteps - clock.stepperCurrentStep;
                    if (iToGo < clock.sensorFinishSteps)
                        clock.stepperTargetSteps += (clock.sensorFinishSteps - iToGo);
                    else
                        clock.stepperTargetSteps -= (iToGo - clock.sensorFinishSteps);
                    // clock.stepperTargetSteps -= clock.sensorFinishSteps;

                    if (sys.toLog[sys.SENSOR_HIT])
                    {
                        String sMsg = "min: " + String(min) + " was:" + String(iToGo) + " now:" + String(clock.stepperTargetSteps);
                        fileManager.writeLog(LogCodes::SENSORHIT, sMsg);
                    }
                }
                clock.sensorHitTime = min;
                clock.sensorCountDown = clock.sensorTrigger;
            }
        }
        else
        {
            clock.sensorCountUp = 0;
        }
    }
    else // count down if sensor light is not observed
    {
        if (!pos)
        {
            clock.sensorCountDown--;
            // Look for sensor trigger down
            if (clock.sensorCountDown == 0)
            {
                clock.sensorOn = false;
                clock.sensorCountUp = 0;
            }
            else
            {
                clock.sensorCountDown = clock.sensorTrigger;
            }
        }
    }
}
uint32_t ClockMgr::getCurrentInterval()
{
    ClockMgr &clock = ClockMgr::getInstance();

    if (clock.stepperCurrentStep >= rampLength)
    {
        return cruiseInterval; // Done ramping, return cruising speed
    }
    else
    {
        // Linear ramp: current = start - ( (start - cruise) * (currentStep / rampLength) )
        return startInterval - ((startInterval - cruiseInterval) * clock.stepperCurrentStep / rampLength);
    }
}
void ClockMgr::syncHour()
{
    ClockMgr &clock = ClockMgr::getInstance();
    TimeMgr &time = TimeMgr::getInstance();
    FileMgr &fileManager = FileMgr::getInstance();
    MainSys &sys = MainSys::getInstance();

    clock.sensorFineTune = false;
    clock.sensorOn = false;
    int iSteps = 0;
    int iDiff = 0;
    int iAdjust = 0;

    Serial.printf("In syncHour... sensorHitTime:[%d]\n", clock.sensorHitTime);
    // Serial.printf("In syncHour... sensorHitTime:[%d]\n", clock.sensorHitTime);
    if (clock.sensorHitTime != 0)
    {
        if (clock.sensorHitTime > 30) // Clock is fast move minute hand backward
        {
            iDiff = 60 - clock.sensorHitTime;
            iSteps = ((iDiff + 2) * clock.stepsMinute);
            iSteps = 0 - iSteps;
            iAdjust = 0 - iDiff;
        }
        else // Clock is slow, move hand forward
        {
            // iSteps = clock.sensorHitTime * clock.stepsMinute;
            iAdjust = clock.sensorHitTime;
            iSteps = 8; // token move forward
        }

        Serial.printf("  Adjusting... iSteps:[%d], iAdjust:[%d]\n", iSteps, iAdjust);

        // Log this adjustment
        if (sys.toLog[sys.CLOCK_SYNC])
        {
            String sMsg = "Adjusting " + String(iAdjust) + " minutes";
            fileManager.writeLog(LogCodes::CLOCKSYNC, sMsg);
        }

        // Change rotate mode to effect adjustment
        clock.rotateState = clock.SYNC_CLOCK;
        clock.rotate(iSteps);
    }
}
#ifdef ROTATE_TIMER // The clock motor uses a timer and state machine instead of static stepping

void ClockMgr::rotate(int iStep)
{
    ClockMgr &clock = ClockMgr::getInstance();

    // Setup variables
    clock.stepperPhase = 0;
    clock.stepperDelta = (iStep > 0) ? 1 : 7;
    clock.stepperTargetSteps = (iStep > 0) ? iStep : -iStep;
    clock.stepperCurrentStep = 0;
    clock.isMovingMotor = true;
    clock.isMotorTimerTriggered = false;
    if (iStep > 0) // ignore sensor when moving backwards
        clock.turnOnSensorLED();

    // Finish motor movement in timeTick();
    timerAlarmWrite(clock.stepTimer, clock.getCurrentInterval(), true);
    timerAlarmEnable(clock.stepTimer);
}
void ClockMgr::timeTick()
{
    ClockMgr &clock = ClockMgr::getInstance();

    if (clock.isMovingMotor)
    {
        if (clock.isMotorTimerTriggered)
        {
            clock.motorTick();
        }
    }
    else
        clock.minuteTick();
}
void ClockMgr::motorTick()
{
    ClockMgr &clock = ClockMgr::getInstance();
    TimeMgr &time = TimeMgr::getInstance();

    int iSensorVal = 0;

    int iCurMin = time.getMinute();
    iSensorVal = clock.readSensor();
    bool bSensorReadsPositive = (iSensorVal > (clock.sensorBaseline * 3));
    clock.checkSensorPosition(iCurMin, iSensorVal, bSensorReadsPositive);

    switch (rotateState) // process motor moving states...
    {
    case MOVE_MINUTE:
        clock.stepCount++;
        break;

    case GET_SENSOR_AVERAGE: // accumulate sensor readings, averaged later...
        clock.sensorTotal += iSensorVal;
        break;

    case FIND_SENSOR:
        if (clock.sensorOn)
            clock.motorFinished();
        break;

    case CONFIG_SENSOR:
        if (clock.sensorOn && !clock.sensorFineTune)
        {
            clock.motorFinished();
        }
        break;
    }

    // Check the current motor step to see if target has been reached...
    if (clock.stepperCurrentStep < clock.stepperTargetSteps)
    {
        // Step the motor one phase shift
        clock.stepperPhase = (clock.stepperPhase + clock.stepperDelta) % 8;
        for (int i = 0; i < 4; i++)
        {
            digitalWrite(clock.stepperPorts[i], clock.stepperSequence[clock.stepperPhase][i]);
        }
        clock.stepperCurrentStep++;
        timerAlarmWrite(clock.stepTimer, clock.getCurrentInterval(), true);
        clock.isMotorTimerTriggered = false;

        return;
    }
    else // Done moving
    {
        clock.motorFinished();
    }
}
void ClockMgr::motorFinished()
{
    FileMgr &fileManager = FileMgr::getInstance();
    ClockMgr &clock = ClockMgr::getInstance();
    TimeMgr &time = TimeMgr::getInstance();
    Web &web = Web::getInstance();

    int iCurMin = time.getMinute();

    // power cut.
    for (int i = 0; i < 4; i++)
    {
        digitalWrite(clock.stepperPorts[i], LOW);
    }
    // Turn off sensor and rotate timer
    clock.turnOffSensorLED();
    timerAlarmDisable(clock.stepTimer);
    clock.isMovingMotor = false;
    String sMsg = "";
    int iOrigSensor = clock.sensorBaseline;
    char buf[10];

    switch (rotateState)
    {
    case MOVE_MINUTE:
        clock.rotateState = clock.NONE;
        if (iCurMin == 0)
        {
            // Serial.printf("Hour reached, calling syncHour...\n");
            clock.syncHour();
        }
        break;

    case GET_SENSOR_AVERAGE:
        rotateState = clock.NONE;
        clock.sensorBaseline = clock.sensorTotal / clock.stepperTargetSteps;
        if (clock.sensorBaseline < 50)
            clock.sensorBaseline = 50;
        Serial.printf("Avg sensor reading is: [%ld]\n", clock.sensorBaseline);
        sMsg = String(iOrigSensor) + "->" + String(clock.sensorBaseline);
        fileManager.writeLog(LogCodes::SENSORAVG, sMsg);
        fileManager.archiveConfig();

        clock.rotate(-5200);
        break;

    case CLOCK_SET:
        // If the clock was set by moving backward, compensate for gear backlash.
        //    Move forward 200 steps.
        //    The clockSet function added the extra 200 steps going backward.
        if (clock.stepperDelta == 7) // moving backward
        {
            clock.rotate(200);
        }
        else
        {
            clock.rotateState = clock.NONE;
            clock.sensorHitTime = 0;
            int minChange = ((iCurMin == 0) ? 60 : iCurMin) - clock.lastMinute;
            if (minChange > 0)
            {
                clock.lastMinute = time.getMinute();
                clock.moveMinute(minChange);
            }
        }
        break;

    case FIND_SENSOR:
        clock.sensorHitTime = 0;
        clock.rotateState = clock.NONE;
        clock.rotate(clock.sensorFinishSteps); // finish move to top of clock (12)
        break;

    case SYNC_CLOCK:
        clock.sensorOn = false;
        clock.rotateState = clock.FIND_SENSOR;
        clock.rotate(clock.stepsHour); // will break when sensor turns on (in motorTick())
        break;

    case CONFIG_SENSOR:
        clock.sensorFineTune = true;
        JsonDocument doc;
        doc["type"] = "sensor_config_found";
        String output;
        serializeJson(doc, output);
        web.ws.textAll(output);
        break;
    }
}
void ClockMgr::minuteTick()
{
    FileMgr &fileManager = FileMgr::getInstance();
    Oled &oled = Oled::getInstance();
    Web &web = Web::getInstance();
    ClockMgr &clock = ClockMgr::getInstance();
    Menu &menu = Menu::getInstance(BUTTON1, BUTTON2);
    TimeMgr &time = TimeMgr::getInstance();

    // Ignore if in multi-step-state
    if ((clock.rotateState == CONFIG_SENSOR) ||
        (clock.rotateState == SYNC_CLOCK) ||
        (clock.rotateState == CLOCK_SET))
        return;

    int iLocalMinute = time.getMinute();
    int iLocalHour = time.getHour();
    if (iLocalMinute != clock.lastMinute) // If a minute has passed
    {
        // Serial.printf("Minute has elapsed...\n");
        clock.clockTime = time.formatTime(iLocalHour, iLocalMinute);

        // Sync with Internet time at 3:10AM (arbitrary time)
        if ((iLocalHour == 3) && (iLocalMinute == 10))
        {
            // At 3:10 AM...
            //    Check for time discrepancies, reset clock if difference.
            //    This could be processor clock drift or seasonal time change.
            time.setupDateTime(); // Update the time from the Internet

            // Move the clock if local time is not equal to the perceived clock time
            // Should only happen during seasonal time changes or MCU time drift
            if ((iLocalHour != time.getHour()) || (iLocalMinute != time.getMinute()))
            {
                char msg[50];
                sprintf(msg, "Local: %s Clock: %s", time.formatTime(time.getHour(), time.getMinute()), clock.clockTime);
                fileManager.writeLog(LogCodes::CLOCKFIX, msg);
                clock.setClock();
            }
            else
            {
                // Serial.printf("In minuteTick: iLocalMinute:[%d], lastMinute:[%d]\n", iLocalMinute, clock.lastMinute);
                clock.moveMinute(((iLocalMinute == 0) ? 60 : iLocalMinute) - clock.lastMinute); // Move the clock one minute forward.
            }
        }
        else
        {
            // Serial.printf("In minuteTick: iLocalMinute:[%d], lastMinute:[%d]\n", iLocalMinute, clock.lastMinute);
            clock.moveMinute(((iLocalMinute == 0) ? 60 : iLocalMinute) - clock.lastMinute); // Move the clock one minute forward.
                                                                                            // Serial.printf("Minute passed. Clock time: %s\n", clockTime.c_str());
        }
        clock.lastMinute = iLocalMinute;

        fileManager.fwrite(fileManager.clockTimePath, clock.clockTime.c_str()); // Save time to EEPROM

        // Update the web page with times
        JsonDocument doc;
        String sTime = time.getTime("%r");
        doc["type"] = "show_time";
        doc["local_time"] = sTime;
        String output;
        serializeJson(doc, output);
        web.ws.textAll(output);
        // web.ws.textAll("localTime##" + time.getTime("%r"));

        doc["type"] = "clock_time";
        doc["clock_time"] = clock.clockTime;
        serializeJson(doc, output);
        web.ws.textAll(output);

        web.ws.cleanupClients(); // may need to be handled more often (see ESAsyncWebServer GitHub page)

        if (oled.isDisplayOn && (menu.currentList->getState() == STATUS_MENU))
        {
#ifdef OLED_TALL
            oled.writeLine("", 6);
            oled.writeLine(time.getTime("%r"), 6);
#else
            oled.writeLine(time.getTime("%r"), 2);
#endif
        }

        web.checkWiFi();
    }
}

#else // Static timeTick
void ClockMgr::timeTick()
{
    FileMgr &fileManager = FileMgr::getInstance();
    Oled &oled = Oled::getInstance();
    Web &web = Web::getInstance();
    ClockMgr &clock = ClockMgr::getInstance();

    if (clock.isSettingClock)
    {
        // Serial.printf("Got to isSettingClock\n");
        clock.setClock();
    }
    // If a minute has passed
    int iLocalMinute = clock.getMinute();
    int iLocalHour = clock.getHour();
    if (iLocalMinute != clock.lastMinute)
    {
        clock.lastMinute = iLocalMinute;
        clockTime = formatTime(iLocalHour, iLocalMinute);

        // Need to review this.  It is not working as expected.
        // We are saving the time here before checking for time discrepancies
        fileManager.fwrite(fileManager.clockTimePath, clock.clockTime.c_str()); // Save time to EEPROM

        clock.moveMinute(); // Move the clock one minute forward.
        // Serial.printf("Minute passed. Clock time: %s\n", clockTime.c_str());

        if ((iLocalHour == 3) && (iLocalMinute == 10))
        {
            // At 3:00 AM...
            //    Check for time discrepancies, reset clock if difference.
            //    This could be processor clock drift or seasonal time change.
            clock.setupDateTime(clock.ntpPool, clock.timezone); // Update the time from the Internet

            // Move the clock if local time is not equal to the perceived clock time
            // Should only happen during seasonal time changes
            if ((iLocalHour != clock.getHour()) || (iLocalMinute != clock.getMinute()))
            {
                char msg[50];
                sprintf(msg, "Local: %s Clock: %s", formatTime(getHour(), getMinute()), clockTime);
                // FIX fileManager.writeLog("CLOCKFIX", msg);
                isSettingClock = true;
            }
        }
        // Serial.printf("Time check. Local: %s", getTime("%r"));
        // setupDateTime(ntpPool, timezone);
        // Serial.printf(", Updated: %s\n", getTime("%r"));
        // Update the web page with times
        web.ws.textAll("localTime##" + clock.getTime("%r"));
        web.ws.textAll("clockTime##" + clock.clockTime);

        // Look for lighting schedule trigger
        // for (int i = 0; i < scheduleCount; i++)
        // {
        //     // Serial.printf("Check schedule. localtm: %s, time: %s, color: %s\n", localtm, schedules[i].sTime, schedules[i].sColor);
        //     if (schedules[i].sTime == clockTime)
        //     {
        //         ledLevel = schedules[i].iLevel;
        //         ledColor = schedules[i].sColor;
        //         writeFile(SPIFFS, e_ledLevelPath, ledLevelNumber(ledLevel).c_str());
        //         writeFile(SPIFFS, e_ledColorPath, ledColor.c_str());
        //         lighting = "Color: " + ledColor + " Level: " + ledLevelNumber(ledLevel);
        //         writeLineDisplay(0, 1, ledColor + ", " + ledLevelNumber(ledLevel));
        //         // writeLog("SETLIGHT", lighting);
        //         setupLighting();
        //     }
        // }
        // if (!oled.isDisplayOn)
        //     oled.displayStatus();

        web.ws.cleanupClients(); // may need to be handled more often (see ESAsyncWebServer GitHub page)

#ifdef SCREEN_BIG
        if (oled.isDisplayOn)
            oled.writeLine("         " + clock.getTime("%r"), 5);
#endif
    }
}
void ClockMgr::rotate(int iStep)
{
    ClockMgr &clock = ClockMgr::getInstance();

    // Serial.printf("Entering rotate()...steps: %d\n", iStep);
    int iLastSec = 0;
    if (iStep > 0)
        clock.steps_plus_completed += iStep;
    else
        clock.steps_minus_completed += iStep;

    static int iPhase = 0;
    int i, j;
    int iDelta = (iStep > 0) ? 1 : 7;
    // Serial.printf("Stepper ports %d, %d, %d, %d\n",stepperPorts[0],stepperPorts[1],stepperPorts[2],stepperPorts[3]);

    iStep = (iStep > 0) ? iStep : -iStep;
    for (j = 0; j < iStep; j++)
    {
        iPhase = (iPhase + iDelta) % 8;
        for (i = 0; i < 4; i++)
        {
            digitalWrite(clock.g_stepperPorts[i], clock.g_stepperSequence[iPhase][i]);
        }
        delay(clock.g_stepperDelaytime);
    }
    // power cut
    for (i = 0; i < 4; i++)
    {
        digitalWrite(clock.g_stepperPorts[i], LOW);
    }
}
#endif
