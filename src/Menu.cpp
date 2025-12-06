#include "Menu.h"

int menuTmpVal = 0;
bool menuTmpSaved = false;

void Menu::begin()
{
    // Attach event handlers for Button 1
    button1.attachClick([]()
                        { getInstance(BUTTON1, BUTTON2).handleButton1Click(); });
    button1.attachDoubleClick([]()
                              { getInstance(BUTTON1, BUTTON2).handleButton1DoubleClick(); });
    button1.attachLongPressStart([]()
                                 { getInstance(BUTTON1, BUTTON2).handleButton1LongPress(); });

    // Attach event handlers for Button 2
    button2.attachClick([]()
                        { getInstance(BUTTON1, BUTTON2).handleButton2Click(); });
    button2.attachDoubleClick([]()
                              { getInstance(BUTTON1, BUTTON2).handleButton2DoubleClick(); });
    button2.attachLongPressStart([]()
                                 { getInstance(BUTTON1, BUTTON2).handleButton2LongPress(); });

    // Create each menu/list structure

    mainMenu.addItem("Status", &statusMenu);
    mainMenu.addItem("Color", &colorMenu);
    mainMenu.addItem("Brightness", &brightnessMenu);
#ifdef LIGHTS
    mainMenu.addItem("LED Left count", &ledCountLMenu);
    mainMenu.addItem("LED Right count", &ledCountRMenu);
#endif
    mainMenu.addItem("System Information", &systemInfoMenu);
    mainMenu.addItem("Logs", &logsMenu);
    mainMenu.addItem("Help", &helpMenu);

#ifdef OLED_TALL
    statusMenu.addItem("", nullptr);
    statusMenu.addItem("Name: [LIGHTNAME]", nullptr);
    statusMenu.addItem("[COLOR] [BRIGHTNESS]%", nullptr);
#endif
    statusMenu.addItem("IP:[IPNUMBER]", nullptr);
    statusMenu.addItem("DNS:[NETWORKNAME]", nullptr);
#ifdef CLOCKS
    statusMenu.addItem("[TIME]", nullptr);
#else
    statusMenu.addItem("LEDs L:[LED_COUNT_LEFT] R:[LED_COUNT_RIGHT]", nullptr);
#endif

    colorMenu.addItem("Warm White", nullptr);
    colorMenu.addItem("Soft White", nullptr);
    colorMenu.addItem("White", nullptr);
    colorMenu.addItem("Daylight", nullptr);
    colorMenu.addItem("Cool White", nullptr);
    colorMenu.addItem("Red", nullptr);
    colorMenu.addItem("Crimson", nullptr);
    colorMenu.addItem("Salmon", nullptr);
    colorMenu.addItem("Orange", nullptr);
    colorMenu.addItem("Gold", nullptr);
    colorMenu.addItem("Yellow", nullptr);
    colorMenu.addItem("Green", nullptr);
    colorMenu.addItem("Turquoise", nullptr);
    colorMenu.addItem("Sky Blue", nullptr);
    colorMenu.addItem("Blue", nullptr);
    colorMenu.addItem("Purple", nullptr);
    colorMenu.addItem("Magenta", nullptr);
    colorMenu.addItem("Pink", nullptr);
    colorMenu.addItem("Lavender", nullptr);
    colorMenu.addItem("Rolling", nullptr);
    colorMenu.addItem("Sparkle", nullptr);
    colorMenu.addItem("Fade", nullptr);

    brightnessMenu.addItem("", nullptr);
    brightnessMenu.addItem("Brightness:[TMP_BRIGHT]", nullptr);
    brightnessMenu.addItem("", nullptr);
    brightnessMenu.addItem("Double:Change 10", nullptr);
    brightnessMenu.addItem("Long press B to save", nullptr);

    ledCountLMenu.addItem("", nullptr);
    ledCountLMenu.addItem("Left:[TMP_COUNT_L]", nullptr);
    ledCountLMenu.addItem("", nullptr);
    ledCountLMenu.addItem("Double:Change 20", nullptr);
    ledCountLMenu.addItem("Long press B to Save", nullptr);

    ledCountRMenu.addItem("", nullptr);
    ledCountRMenu.addItem("Right:[TMP_COUNT_R]", nullptr);
    ledCountRMenu.addItem("", nullptr);
    ledCountRMenu.addItem("Double:Change 20", nullptr);
    ledCountRMenu.addItem("Long press B to save", nullptr);

    systemInfoMenu.addItem("", nullptr);

    logsMenu.addItem("", nullptr);

    helpMenu.addItem("A:Up", nullptr);
    helpMenu.addItem("B:Down", nullptr);
    helpMenu.addItem("A double:Select", nullptr);
    helpMenu.addItem("A long:Go to Main", nullptr);
    helpMenu.addItem("A+B:Restart", nullptr);

    currentList = &statusMenu;
    // currentList->display();
};

void Menu::check()
{
  TimeMgr &timeMgr = TimeMgr::getInstance();
    // Continuously check for button events
    button1.tick();
    button2.tick();
    checkSimultaneousPress();
// if(timeMgr.getHour() == 4 && timeMgr.getm)
}
String showEvent(int event)
{
    switch (event)
    {
    case SINGLE_CLICK1:
        return "SINGLE_CLICK1";
    case SINGLE_CLICK2:
        return "SINGLE_CLICK2";
    case DOUBLE_CLICK1:
        return "DOUBLE_CLICK1";
    case DOUBLE_CLICK2:
        return "DOUBLE_CLICK2";
    case LONG_PRESS1:
        return "LONG_PRESS1";
    case LONG_PRESS2:
        return "LONG_PRESS2";
    default:
        return "UNKNOWN";
    }
}
String showState(MenuState state)
{
    switch (state)
    {
    case MAIN_MENU:
        return "MAIN_MENU";
    case STATUS_MENU:
        return "STATUS_MENU";
    case COLOR_MENU:
        return "COLOR_MENU";
    case BRIGHTNESS_MENU:
        return "BRIGHTNESS_MENU";
    case LED_COUNTL_MENU:
        return "LED_COUNTL_MENU";
    case LED_COUNTR_MENU:
        return "LED_COUNTR_MENU";
    case SYSTEM_INFO_MENU:
        return "SYSTEM_INFO_MENU";
    case LOGS_MENU:
        return "LOGS_MENU";
    case HELP_MENU:
        return "HELP_MENU";
    default:
        return "UNKNOWN";
    }
}

void Menu::loadMenuList(MenuList *list, String content)
{
    // JsonDocument doc
    int lineIdx = content.indexOf("~");
    String sLine = content.substring(0, lineIdx);
    do
    {
        list->addItem(sLine, nullptr);
        content = content.substring(lineIdx + 1);
        lineIdx = content.indexOf("~");
        sLine = content.substring(0, lineIdx);
    } while (sLine != "");
}

void Menu::handleButtonEvent(int event)
{
    MenuState state = currentList->getState();
    Oled &oled = Oled::getInstance();
    FileMgr &fileManager = FileMgr::getInstance();
    Menu &menu = Menu::getInstance(BUTTON1, BUTTON2);

    if (!oled.isDisplayOn)
    {
        oled.resetDisplayTimer();
        menu.currentList->display();
        return;
    }

    // Serial.printf("Handling event %s in state (%d) %s\n", showEvent(event), state, showState(state).c_str());
    switch (state)
    {
    case MAIN_MENU:
        if (event == DOUBLE_CLICK2)
        {
            currentList->jumpToTop();
        }
        if (event == SINGLE_CLICK2)
        {
            currentList->move(1);
        }
        if (event == SINGLE_CLICK1)
        {
            currentList->move(-1);
        }
        if (event == DOUBLE_CLICK1 || event == LONG_PRESS2)
        {
            currentList = mainMenu.getItem(currentList->getSelected()).linkedTo;
            if (currentList->getState() == BRIGHTNESS_MENU)
                menuTmpVal = (int)(ceil((LEDsLeft.getBrightness() / 254.0) * 100.0));
            if (currentList->getState() == LED_COUNTL_MENU)
                menuTmpVal = LEDsLeft.getLEDCount();
            if (currentList->getState() == LED_COUNTR_MENU)
                menuTmpVal = LEDsLeft.getLEDCount();
            if (currentList->getState() == LOGS_MENU)
            {
                // Entering Logs menu. Fill menu item list with log information.
                // loadMenuList(currentList, fileManager.getLogs());
            }
            if (currentList->getState() == SYSTEM_INFO_MENU)
            {
                // Entering System Information menu. Fill menu item list with System Information.
                loadMenuList(currentList, fileManager.getSysInfo());
            }
        }
        break;
    case STATUS_MENU:
        // Serial.println("Entering Main menu");
        currentList = &mainMenu;
        break;
    case COLOR_MENU:
        if (event == DOUBLE_CLICK2)
        {
            currentList->jumpToTop();
        }
        if (event == SINGLE_CLICK1)
        {
            currentList->move(1);
        }
        if (event == SINGLE_CLICK2)
        {
            currentList->move(-1);
        }
        if (event == DOUBLE_CLICK1 || event == LONG_PRESS2)
        {
            // processColor(currentList->getItem(currentList->getSelected()).title.c_str());
            LEDsLeft.putColor(currentList->getItem(currentList->getSelected()).title);
            fileManager.archiveConfig();
        }
        if (event == LONG_PRESS1)
        {
            currentList = &mainMenu;
        }
        break;
    case BRIGHTNESS_MENU:
        if (event == SINGLE_CLICK1)
        {
            menuTmpVal = menuTmpVal < 100 ? menuTmpVal + 1 : 100;
        }
        if (event == SINGLE_CLICK2)
        {
            menuTmpVal = menuTmpVal > 1 ? menuTmpVal - 1 : 0;
        }
        if (event == DOUBLE_CLICK1)
        {
            menuTmpVal = menuTmpVal < 90 ? menuTmpVal + 10 : 100;
        }
        if (event == DOUBLE_CLICK2)
        {
            menuTmpVal = menuTmpVal > 10 ? menuTmpVal - 10 : 0;
        }
        if (event == LONG_PRESS2)
        {
            // Serial.printf("Save new brightness: [%d]\n", menuTmpVal);
            // leds.putColor(col);
            LEDsLeft.putBrightness(254 * menuTmpVal / 100.0);
            fileManager.archiveConfig();
            menuTmpSaved = true;
        }
        if (event == LONG_PRESS1)
        {
            currentList = &mainMenu;
            menuTmpSaved = true;
        }
        break;
    case LED_COUNTL_MENU:
    case LED_COUNTR_MENU:
        if (event == SINGLE_CLICK1)
        {
            menuTmpVal = menuTmpVal < MAX_LEDS ? menuTmpVal + 1 : MAX_LEDS;
        }
        if (event == SINGLE_CLICK2)
        {
            menuTmpVal = menuTmpVal > 1 ? menuTmpVal - 1 : 0;
        }
        if (event == DOUBLE_CLICK1)
        {
            menuTmpVal = menuTmpVal < MAX_LEDS - 20 ? menuTmpVal + 20 : MAX_LEDS;
        }
        if (event == DOUBLE_CLICK2)
        {
            menuTmpVal = menuTmpVal > 20 ? menuTmpVal - 20 : 0;
        }
        if (event == LONG_PRESS2)
        {
            if (currentList->getState() == LED_COUNTL_MENU)
            {
                // leftStrip.resizeLights(menuTmpVal, leftStrip.getLEDCount());
                // Serial.printf("Save new LED Left Count: [%d]\n", menuTmpVal);
            }
            if (currentList->getState() == LED_COUNTR_MENU)
            {
                // leftStrip.resizeLights(leftStrip.getLEDCount(), menuTmpVal);
                // Serial.printf("Save new LED Right Count: [%d]\n", menuTmpVal);
            }
            menuTmpSaved = true;
        }
        if (event == LONG_PRESS1)
        {
            currentList = &mainMenu;
        }
        break;
    case SYSTEM_INFO_MENU:
        if (event == DOUBLE_CLICK2)
        {
            currentList->jumpToTop();
        }
        if (event == LONG_PRESS1 || event == LONG_PRESS2)
        {
            currentList = &mainMenu;
        }
        if (event == SINGLE_CLICK2)
        {
            currentList->move(1);
        }
        if (event == SINGLE_CLICK1)
        {
            currentList->move(-1);
        }
        break;
    case LOGS_MENU:
        if (event == DOUBLE_CLICK2)
        {
            currentList->jumpToTop();
        }
        if (event == LONG_PRESS1 || event == LONG_PRESS2)
        {
            currentList = &mainMenu;
        }
        if (event == SINGLE_CLICK2)
        {
            currentList->move(1);
        }
        if (event == SINGLE_CLICK1)
        {
            currentList->move(-1);
        }
        break;
    case HELP_MENU:
        if (event == LONG_PRESS1 || event == LONG_PRESS2)
        {
            currentList = &mainMenu;
        }
        break;
    default:
        break;
        // Add more cases for other states
    }
    currentList->display();
    oled.resetDisplayTimer();
    menuTmpSaved = false;
}
void Menu::handleButton1Click()
{
    Serial.println("Button 1: Single click");
    handleButtonEvent(SINGLE_CLICK1);
}
void Menu::handleButton1DoubleClick()
{
    Serial.println("Button 1: Double click");
    handleButtonEvent(DOUBLE_CLICK1);
}
void Menu::handleButton1LongPress()
{
    Serial.println("Button 1: Long press");
    handleButtonEvent(LONG_PRESS1);
}
void Menu::handleButton2Click()
{
    Serial.println("Button 2: Single click");
    handleButtonEvent(SINGLE_CLICK2);
}
void Menu::handleButton2DoubleClick()
{
    Serial.println("Button 2: Double click");
    handleButtonEvent(DOUBLE_CLICK2);
}
void Menu::handleButton2LongPress()
{
    Serial.println("Button 2: Long press");
    handleButtonEvent(LONG_PRESS2);
}
void Menu::checkSimultaneousPress()
{
    if (digitalRead(BUTTON1) == LOW && digitalRead(BUTTON2) == LOW)
    {
        if (millis() - lastSimultaneousPressTime > debounceTime)
        {
            // Serial.println("Both buttons pressed simultaneously!");
            lastSimultaneousPressTime = millis();
            ESP.restart();
        }
    }
}

String MenuList::expand(String str)
{
    MainSys &sys = MainSys::getInstance();
#ifdef CLOCKS
    TimeMgr &time = TimeMgr::getInstance();
#endif
    if (str.indexOf("[LIGHTNAME]") != -1)
        str.replace("[LIGHTNAME]", sys.discoveryName);
    if (str.indexOf("[COLOR]") != -1)
        str.replace("[COLOR]", LEDsLeft.getColor());
    if (str.indexOf("[BRIGHTNESS]") != -1)
        str.replace("[BRIGHTNESS]", String((int)(ceil((LEDsLeft.getBrightness() / 254.0) * 100.0))));
    if (str.indexOf("[IPNUMBER]") != -1)
        str.replace("[IPNUMBER]", WiFi.localIP().toString());
    if (str.indexOf("[NETWORKNAME]") != -1)
        str.replace("[NETWORKNAME]", sys.networkName + ".local");
#ifdef CLOCKS
    if (str.indexOf("[TIME]") != -1)
        str.replace("[TIME]", time.getTime("%r"));
#endif
    if (str.indexOf("[LED_COUNT_LEFT]") != -1)
        str.replace("[LED_COUNT_LEFT]", String(LEDsLeft.getLEDCount()));
    if (str.indexOf("[LED_COUNT_RIGHT]") != -1)
        str.replace("[LED_COUNT_RIGHT]", String(LEDsLeft.getLEDCount()));
    if (str.indexOf("[TMP_BRIGHT]") != -1)
        str.replace("[TMP_BRIGHT]", String(menuTmpVal) + (menuTmpSaved ? " *" : ""));
    if (str.indexOf("[TMP_COUNT_L]") != -1)
        str.replace("[TMP_COUNT_L]", String(menuTmpVal) + (menuTmpSaved ? " *" : ""));
    if (str.indexOf("[TMP_COUNT_R]") != -1)
        str.replace("[TMP_COUNT_R]", String(menuTmpVal) + (menuTmpSaved ? " *" : ""));

    return str;
}
