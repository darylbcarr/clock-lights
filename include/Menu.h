#ifndef MENU_H
#define MENU_H

#include "main.h"
// #include "Oled.h"

#ifdef ESP32S3MCU
#define BUTTON1 BTN1_S3
#define BUTTON2 BTN2_S3
#else
#ifdef LIGHTS
#define BUTTON1 BTN1_LIGHTS
#define BUTTON2 BTN2_LIGHTS
#else
#define BUTTON1 BTN1_CLOCK
#define BUTTON2 BTN2_CLOCK
#endif
#endif

#define MENU_DISPLAY_LINES 7
#define MENU_SCROLL_LINES 6

enum MenuState // Menu states
{
    MAIN_MENU,
    STATUS_MENU,
    COLOR_MENU,
    BRIGHTNESS_MENU,
    LED_COUNTL_MENU,
    LED_COUNTR_MENU,
    SYSTEM_INFO_MENU,
    LOGS_MENU,
    HELP_MENU,
    NONE
};
enum ButtonEvent // Button events
{
    SINGLE_CLICK1,
    DOUBLE_CLICK1,
    LONG_PRESS1,
    SINGLE_CLICK2,
    DOUBLE_CLICK2,
    LONG_PRESS2
};

class MenuList;

struct MenuItem
{
    String title;
    MenuList *linkedTo;
    // std::function<void()> callback;
};

class MenuList
{
private:
    String title;
    bool isAddressable;
    MenuState state;
    int itemSelected = 0;
    int itemStart = 0;
    std::vector<MenuItem> items;

public:
    MenuList(String title, bool addressable, MenuState state) : title(title), isAddressable(addressable), state(state) {}

    void addItem(const String &title, MenuList *linkedTo)
    {
        items.push_back({title, linkedTo});
    }
    void display()
    {
        Oled &oled = Oled::getInstance();

        // Serial.println();
        // Serial.println("Starting display...");

        oled.clearDisplay();
        // Serial.println("After clearDisplay...");
        int idx = itemStart;
        // Serial.println("Got here 1...");
#ifdef OLED_TALL
        oled.writeCentered(title.c_str(), 0);
        int line = 1;
        // Serial.println("Got here 2...");
#else
        int line = 0;

#endif
        if (getState() == LOGS_MENU)
        {
        // Serial.println("Got here 3...");
            String info = items[itemSelected + 1].title;
            int pnt1 = info.indexOf("|");
            String s2 = info.substring(pnt1 + 1);
            int pnt2 = s2.indexOf("|");
            // Serial.printf("Logs, items=[%d], itemSelected=[%d], info=[%s], s2=[%s], pnt1=[%d], pnt2=[%d]\n", items.size(), itemSelected, info.c_str(), s2.c_str(), pnt1, pnt2);

            oled.writeLine(info.substring(0, pnt1) + ":", 2);
            oled.writeLine("   " + s2.substring(0, pnt2), 4);
            s2 = s2.substring(pnt2 + 1);
            if (s2 != "&nbsp;")
            {
                oled.writeLine("   " + s2, 5);
            }
        // Serial.println("Got here 4...");
        }
        else if (getState() == SYSTEM_INFO_MENU)
        {
            String info = items[itemSelected + 1].title;
            // Serial.printf("SysInfo, items=[%d], itemSelected=[%d], info=[%s]\n", items.size(), itemSelected, info);
            int pnt = info.indexOf("|");

            oled.writeLine(info.substring(0, pnt) + ":", 2);
            oled.writeLine("   " + info.substring(pnt + 1), 4);
        // Serial.println("Got here 5...");
        }
        else
        {
            do
            {
                if (idx == itemSelected && isAddressable)
                {
                    oled.writeInverted(expand(items[idx].title), line);
                }
                else
                {
                    oled.writeLine(expand(items[idx].title), line);
                }
                idx++;
                line++;

            } while (line <= MENU_SCROLL_LINES && idx < items.size());
        }
    }
    void move(int move)
    {
        // Serial.printf("move start: count:[%d], itemStart=[%d], itemSelected=[%d]\n", items.size(), itemStart, itemSelected);
        if (move == 0)
            return;
        if (move > 0)
        {
            if (itemSelected < items.size() - 1)
            {
                itemSelected++;
                if ((itemSelected - itemStart) == MENU_SCROLL_LINES)
                    itemStart++;
            }
            else
            {
                itemSelected = 0;
                itemStart = 0;
            }
        }
        else
        {
            if (itemSelected > 0)
            {
                itemSelected--;
                if (itemSelected < itemStart)
                    itemStart--;
            }
            else
            {
                itemSelected = items.size() - 1;
                itemStart = items.size() - MENU_SCROLL_LINES;
            }
        }
        // Serial.printf("move end  : count:[%d], itemStart=[%d], itemSelected=[%d]\n", items.size(), itemStart, itemSelected);
    }
    MenuState getState() { return state; }
    int getCount() { return items.size(); }
    MenuItem getItem(int index) { return items[index]; }
    int getSelected() { return itemSelected; }
    String expand(String str);
    void jumpToTop()
    {
        itemStart = 0;
        itemSelected = 0;
    };
};

class Menu
{
private:
    Menu(int pin1, int pin2) : button1(pin1, true), button2(pin2, true) {}
    Menu(const Menu &) = delete;
    Menu &operator=(const Menu &) = delete;

    OneButton button1;
    OneButton button2;

    unsigned long lastSimultaneousPressTime = 0;
    const unsigned long debounceTime = 200; // Debounce time in milliseconds

public:
    static Menu &getInstance(int pin1, int pin2)
    {
        static Menu instance(pin1, pin2); // Static instance created once
        return instance;
    };

    void begin();
    void check();
    void loadMenuList(MenuList *, String);

    MenuList mainMenu = MenuList("Main Menu", true, MAIN_MENU);
    MenuList statusMenu = MenuList("Status", false, STATUS_MENU);
    MenuList colorMenu = MenuList("Color", true, COLOR_MENU);
    MenuList brightnessMenu = MenuList("Set Brightness", false, BRIGHTNESS_MENU);
    MenuList ledCountLMenu = MenuList("LED Left Count", false, LED_COUNTL_MENU);
    MenuList ledCountRMenu = MenuList("LED Right Count", false, LED_COUNTR_MENU);
    MenuList systemInfoMenu = MenuList("System Information", false, SYSTEM_INFO_MENU);
    MenuList logsMenu = MenuList("Logs", false, LOGS_MENU);
    MenuList helpMenu = MenuList("Help", false, HELP_MENU);

    MenuList *currentList = &statusMenu;

    // Handle button events
    void handleButton1Click();
    void handleButton1DoubleClick();
    void handleButton1LongPress();
    void handleButton2Click();
    void handleButton2DoubleClick();
    void handleButton2LongPress();
    void checkSimultaneousPress();
    void handleButtonEvent(int event);
};

#endif // MENU_H