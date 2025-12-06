#include "main.h"
// #include "Effects.h"
// #include "Leds.h"
#include "esp_intr_alloc.h"

Effects::Effects(timer_group_t timerGroup, timer_idx_t timerIndex)
    : _timerGroup(timerGroup), _timerIndex(timerIndex),
      _isTimerInitialized(false), _timerIntervalUs(1000),
      _autoReload(true), _timerTripped(false)
{
}

Effects::~Effects()
{
    if (_isTimerInitialized)
    {
        timer_disable_intr(_timerGroup, _timerIndex);
        timer_deinit(_timerGroup, _timerIndex);
    }
}

bool Effects::begin()
{
    if (_isTimerInitialized)
        return true;

    // Serial.printf("Initializing Effects timer: group %d, index %d\n", _timerGroup, _timerIndex);

    // Hardware initialization here
    timer_config_t config;
    config.divider = 80;
    config.counter_dir = TIMER_COUNT_UP;
    config.counter_en = TIMER_PAUSE;
    config.alarm_en = TIMER_ALARM_EN;
    config.intr_type = TIMER_INTR_LEVEL;
    config.auto_reload = _autoReload ? TIMER_AUTORELOAD_EN : TIMER_AUTORELOAD_DIS;

    esp_err_t err = timer_init(_timerGroup, _timerIndex, &config);
    if (err != ESP_OK)
    {
        Serial.printf("Timer init failed: %d\n", err);
        return false;
    }

    timer_isr_callback_add(_timerGroup, _timerIndex, timerISR, this, 0);

    _isTimerInitialized = true;
    // Serial.println("Effects initialized successfully");
    return true;
}

// void Effects::beginn()
// {
//     // Initialize timer configuration
//     timer_config_t config;
//     config.divider = 80;           // 80 MHz APB clock / 80 = 1 MHz timer clock (1 tick = 1us)
//     config.counter_dir = TIMER_COUNT_UP;
//     config.counter_en = TIMER_PAUSE;
//     config.alarm_en = TIMER_ALARM_EN;
//     config.intr_type = TIMER_INTR_LEVEL;
//     config.auto_reload = _autoReload ? TIMER_AUTORELOAD_EN : TIMER_AUTORELOAD_DIS;

//     timer_init(_timerGroup, _timerIndex, &config);
//     setTimerInterval(_timerIntervalUs, _autoReload);

//     // Set up ISR - now compatible with timer_isr_t signature
//     timer_isr_callback_add(_timerGroup, _timerIndex, timerISR, this, 0);

//     _isTimerInitialized = true;
// }

bool IRAM_ATTR Effects::timerISR(void *arg)
{
    Effects *instance = static_cast<Effects *>(arg);
    if (instance)
    {
        instance->onTimer();
        instance->_timerTripped = true;
    }

    // Clear interrupt status and re-enable alarm
    timer_group_clr_intr_status_in_isr(instance->_timerGroup, instance->_timerIndex);
    timer_group_enable_alarm_in_isr(instance->_timerGroup, instance->_timerIndex);

    // _timerTripped = true; // Flag to indicate timer interrupt

    return true; // ISR must return a boolean value
}

void Effects::setTimerInterval(uint64_t microseconds, bool autoReload)
{
    _timerIntervalUs = microseconds;
    _autoReload = autoReload;

    if (_isTimerInitialized)
    {
        timer_set_alarm_value(_timerGroup, _timerIndex, microseconds);
        timer_set_auto_reload(_timerGroup, _timerIndex, autoReload ? TIMER_AUTORELOAD_EN : TIMER_AUTORELOAD_DIS);
    }
}

void Effects::startTimer()
{
    if (_isTimerInitialized)
    {
        timer_set_counter_value(_timerGroup, _timerIndex, 0);
        timer_start(_timerGroup, _timerIndex);
    }
}

void Effects::stopTimer()
{
    if (_isTimerInitialized)
    {
        timer_pause(_timerGroup, _timerIndex);
    }
}

// void Effects::update()
// {
//     // Base update implementation
// }

void Effects::checkEffects()
{
    if (_timerTripped) // if event timer has arrived.
    {
        _timerTripped = false;

        cycleCount++;

        // Serial.printf("Starting checkEffect/timerTripped. ...\n");
        // Serial.printf("_isFade:[%s], _isSparkle;[%s], _isTwinkle:[%s], _isRolling:[%s]\n", _isFade ? "Y" : "N", _isSparkle ? "Y" : "N", _isTwinkle ? "Y" : "N", _isRolling ? "Y" : "N");
        if (_isComet)
        {
            if (cycleCount > cometSpeed)
            {
                cycleCount = 0;
                // const byte fadeAmt = 50; // Fraction of 256 to fade a pixel by if it is chosen to be faded this pass
                // const int cometSize = 5; // Size of the comet in pixels
                // const int deltaHue = 5;  // How far to step the cycling hue eaxh draw call

                // cometHue = HUE_RED; // Current color
                // cometDirection = 1; // Current direction (-1 or +1)
                // cometPos = 0;       // Current comet postion on strip

                hue += cometColor; // Update the comet color
                cometPos += cometDirection;         // Update the comet position

// Flip the comet direction when it hits either end
#ifdef CLOCKS
                // For clocks we spin the same direction with a 'delay' to account for missing leds at bottom.
                if (cometPos == (myLeds->getLEDCount() + 2 - cometLength))
                    cometPos = 0;
#endif
#ifdef LIGHTS
                if (cometPos == (myLeds->getLEDCount() - cometLength) || cometPos == 0)
                    cometDirection *= -1;
#endif

                // Serial.printf("Comet: length:[%d], color:[%d], hue:[%d], dir:[%d], speed:[%d], tail:[%d] \n", cometLength, cometColor, hue, iDirection, cometSpeed, cometTail);

                // Draw the comet at its current postion
                for (int i = 0; i < cometLength; i++)
                    myLeds->_leds[cometPos + i].setHue(hue);

                // Fade the LEDs one step
                for (int j = 0; j < myLeds->getLEDCount(); j++)
                    if (random(2) == 1)
                        myLeds->_leds[j] = myLeds->_leds[j].fadeToBlackBy(cometTail);

                myLeds->LEDs->showLeds(myLeds->getBrightness());
            }
        }
        else if (_isSparkle)
        {
            int setColor = random(256) + (random(256) << 8) + (random(256) << 16);
            long led = random(myLeds->getLEDCount());
            myLeds->_leds[led] = setColor;

            FastLED.show();
        }
        else if (_isTwinkle)
        {
            if (cycleCount > twinkleSpeed)
            {
                cycleCount = 0;
                // Serial.printf("In Twinkle...\n");
                for (int i = 0; i < myLeds->getLEDCount(); i++)
                {
                    if (random8() < twinkleDensity)
                    {
                        myLeds->_leds[i] = CHSV(random8(), 255, 255); // Random hue, full saturation, full value (brightness)
                    }
                    else
                    {
                        myLeds->_leds[i] = CRGB::Black; // Dim or off
                    }
                }
                myLeds->LEDs->showLeds(myLeds->getBrightness());
            }
        }
        else if (_isRolling)
        {
            if (cycleCount > rollingSpeed)
            {
                cycleCount = 0;
                // rollingOffset = 5; // Offset for the rolling effect

                int l = myLeds->getLEDCount();

                // Fill the LED strip with a gradient
                for (int i = l - 1; i >= 0; i--)
                {
                    myLeds->_leds[i] = CHSV(hue + (i + rollingOffset) * rollMultiplier, 255, 255); // Adjust multiplier for tighter/looser gradient
                }
                // for (int i = 0; i < leds.getRightCount(); i++)
                // {
                //     leds._rightLEDS[i] = CHSV(hue + (i + l + offset) * rollMultiplier, 255, 255); // Adjust multiplier for tighter/looser gradient
                // }
                // FastLED.show();
                myLeds->LEDs->showLeds(myLeds->getBrightness());

                rollingOffset++; // Increment offset for rolling motion
            }
        }
    }
}
bool Effects::inEffectsList(const char *color)
{
    // Serial.printf("inEffectsList. color:[%s]\n", color);
    if (isInList(color))
    {
        _isComet = _isRolling = _isSparkle = _isTwinkle = false;
        uint64_t alarmValue = 0;

        if (strcmp(color, "Comet") == 0)
        {
            alarmValue = alarmComet;
            _isComet = true;
        }
        else if (strcmp(color, "Rolling") == 0)
        {
            alarmValue = alarmRolling;
            _isRolling = true;
        }
        else if (strcmp(color, "Twinkle") == 0)
        {
            alarmValue = alarmTwinkle;
            _isTwinkle = true;
        }
        else if (strcmp(color, "Sparkle") == 0)
        {
            alarmValue = alarmSparkle;
            _isSparkle = true;
        }

        // Serial.printf("Setting effect [%s], ", color);
        // Serial.printf("alarm value to [%ld]\n", alarmValue);

        cycleCount = 0;
        _inEffects = true;
        // timerAlarmWrite(ef._timerEffects, alarmValue, true);
        startTimer(alarmValue);

        return true;
    }
    return false;
}
void Effects::turnOffEffects()
{
    // Effects &ef = Effects::getInstance();

    stopTimer();
    _inEffects = false;
    _isComet = false;
    _isRolling = false;
    _isSparkle = false;
    _isTwinkle = false;
}
void Effects::startTimer(uint64_t alarmValue)
{
    // Serial.print("Starting effects timer...");
    if (!_isTimerInitialized)
    {
        Serial.println("Effects timer FAIL");
        return;
    }
    // Serial.println("SUCCESS");

    stopTimer(); // Stop if running
    setTimerInterval(alarmValue, true);
    // timerAlarmWrite(_timerEffects, alarmValue, true); // Auto-reload
    _timerTripped = false;
    startTimer();

    // timerAlarmEnable(_timerEffects);
    // timerStart(_timerEffects);
}

// void Effects::stopTimer()
// {
//     if (_timerEffects)
//     {
//         timerAlarmDisable(_timerEffects);
//         timerStop(_timerEffects);
//     }
// }
bool Effects::checkTimer()
{
    if (_timerTripped)
    {
        _timerTripped = false; // Reset the flag
        return true;
    }
    return false;
}
// Function to check if a string exists in the list
bool Effects::isInList(const char *target)
{
    for (int i = 0; i < effectListSize; i++)
    {
        if (strcmp(target, effectsList[i]) == 0)
        {
            return true; // String found
        }
    }
    return false; // String not found
}
// void Effects::loadEffects()
// {
//     FileMgr &fileManager = FileMgr::getInstance();
//     // Effects &ef = Effects::getInstance();

//     JsonDocument doc;
//     String effects = fileManager.fread(fileManager.effectsPath);
//     if (effects == "")
//         return;
//     // Serial.printf("Loading effects: [%s]\n", effects.c_str());

//     DeserializationError error = deserializeJson(doc, effects);
//     if (error)
//     {
//         // Serial.print(F("loadEffects deserializeJson() failed: "));
//         Serial.println(error.f_str());
//         return;
//     }
//     JsonObject ef = doc.to<JsonObject>();

//     rollingSpeed = ef["rolling"]["speed"].as<int>();

//     twinkleSpeed = ef["twinkle"]["speed"].as<int>();
//     twinkleDensity = ef["twinkle"]["density"].as<int>();

//     cometLength = ef["comet"]["length"];
//     cometTail = ef["comet"]["tail"].as<int>();
//     cometColor = ef["comet"]["color"].as<int>();
//     cometSpeed = ef["comet"]["speed"].as<int>();
// }
// void Effects::saveEffects()
// {
//     FileMgr &fileManager = FileMgr::getInstance();

//     JsonDocument doc;
//     JsonObject root = doc.to<JsonObject>();
//     root["effects"] = "effects";

//     JsonObject rolling = root["rolling"].to<JsonObject>();
//     rolling["speed"] = rollingSpeed;

//     JsonObject twinkle = root["twinkle"].to<JsonObject>();
//     twinkle["density"] = twinkleDensity;
//     twinkle["speed"] = twinkleSpeed;

//     JsonObject comet = root["comet"].to<JsonObject>();
//     comet["length"] = cometLength;
//     comet["tail"] = cometTail;
//     comet["color"] = cometColor;
//     comet["speed"] = cometSpeed;

//     String output;
//     serializeJson(doc, output);

//     fileManager.fwrite(fileManager.effectsPath, output.c_str());

//     // Serial.printf("Saving effects: [%s]\n", output.c_str());
// }
