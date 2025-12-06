#include "main.h"

Leds::Leds(int pin, char id, timer_group_t timerGroup, timer_idx_t timerIndex)
    : _effects(nullptr), _pin(pin), _id(id), _timerGroup(timerGroup), _timerIndex(timerIndex), _initialized(false)
{
    // Only store parameters, no hardware access
    _effects = new Effects(timerGroup, timerIndex);
}

bool Leds::begin()
{
    if (_initialized)
        return true;

    // Serial.printf("Initializing Leds with timer group %d, index %d\n", _timerGroup, _timerIndex);

    _effects->setLedsParent(this);
    if (!_effects->begin())
    {
        Serial.println("Failed to initialize Effects");
        return false;
    }

    switch (_pin)
    {
    case 0:
        LEDs = &FastLED.addLeds<LED_TYPE, 0, LED_COLOR_ORDER>(_leds, MAX_LEDS);
        break;
    case 1:
        LEDs = &FastLED.addLeds<LED_TYPE, 1, LED_COLOR_ORDER>(_leds, MAX_LEDS);
        break;
    case 2:
        LEDs = &FastLED.addLeds<LED_TYPE, 2, LED_COLOR_ORDER>(_leds, MAX_LEDS);
        break;
    case 3:
        LEDs = &FastLED.addLeds<LED_TYPE, 3, LED_COLOR_ORDER>(_leds, MAX_LEDS);
        break;
    case 4:
        LEDs = &FastLED.addLeds<LED_TYPE, 4, LED_COLOR_ORDER>(_leds, MAX_LEDS);
        break;
    }

    _initialized = true;
    // Serial.println("Leds initialized successfully");
    return true;
}
const String Leds::colorValues[LED_NUM_COLORS][2] = {
    {"16754256", "Warm White"},
    {"16756578", "Soft White"},
    {"16761739", "White"},
    {"16766383", "Daylight"},
    {"16770253", "Cool White"},
    {"16711680", "Red"},
    {"15928121", "Crimson"},
    {"12673597", "Salmon"},
    {"16753920", "Orange"},
    {"16765952", "Gold"},
    {"16711424", "Yellow"},
    {"65280", "Green"},
    {"2350024", "Turquoise"},
    {"65279", "Cyan"},
    {"4822709", "Sky Blue"},
    {"255", "Blue"},
    {"10031597", "Purple"},
    {"16711934", "Magenta"},
    {"10444652", "Pink"},
    {"6242239", "Lavender"},
    {"Rolling", "Rolling"},
    {"Twinkle", "Twinkle"},
    {"Comet", "Comet"}};
void Leds::updateLights()
{
    Web &web = Web::getInstance();
    Oled &oled = Oled::getInstance();
    HueBridge &hueBridge = HueBridge::getInstance();
    Menu &menu = Menu::getInstance(BUTTON1, BUTTON2);
    MainSys &sys = MainSys::getInstance();
    FileMgr &fileManager = FileMgr::getInstance();

    _effects->turnOffEffects();
    int bright = getBrightness();
    String color = getColor();

    uint64_t colorValue = colorToValue(color);

    // If color is an effect, this will setup the effect type and hw timer
    bool bEffects = false;
    if (_effects->inEffectsList(color.c_str()))
    {
        // LEDs->showLeds(bright);
        bEffects = true;
    }

    if (!bEffects)
    {
        int max = getLEDCount();
        fill_solid(_leds, MAX_LEDS, CRGB::Black); // or CRGB(0,0,0)
        for (int dot = 0; dot < max; dot++)
        {
            _leds[dot] = colorValue;
        }
        interrupts();
    }

    LEDs->showLeds(bright);
    delayMicroseconds(50);
    LEDs->showLeds(bright);

    web.updateWebLighting();

    String sMode = "";
    bool bDisplay = true;
#ifdef CLOCKS
    sMode = (_id == 'L') ? "Ring " : "Base ";
#else
    if (_id != 'L')
        bDisplay = false;
#endif
    if (sys.toLog[sys.LED_CHANGE] && bDisplay)
    {
        String sMsg = sMode + "Color: " + color + ", Bright: " + String(bright);
        fileManager.writeLog(LogCodes::LEDCHANGE, sMsg);
    }

    oled.resetDisplayTimer();
    // menu.currentList->display();
}
uint32_t Leds::ctToHex(uint16_t ct) // Function to convert color temperature (mireds) to a hex color value
{
    // Ensure the CT value is within the valid range (153-500 mireds)
    ct = constrain(ct, 153, 500);

    // Convert mireds to Kelvin
    float kelvin = 1000000.0 / ct;

    // Calculate RGB values based on the Kelvin value
    float r, g, b;

    if (kelvin <= 6600)
    {
        // Red
        r = 255;
        g = kelvin / 100 - 2;
        g = -155.25485562709179 - 0.44596950469579133 * g + 104.49216199393888 * log(g);
        b = kelvin / 100 - 10;
        b = -254.76935184120902 + 0.8274096064007395 * b + 115.67994401066147 * log(b);
    }
    else
    {
        // Red
        r = kelvin / 100 - 55;
        r = 351.97690566805693 + 0.114206453784165 * r - 40.25366309332127 * log(r);
        // Green
        g = kelvin / 100 - 50;
        g = 325.4494125711974 + 0.07943456536662342 * g - 28.0852963507957 * log(g);
        // Blue
        b = 255;
    }

    // Constrain RGB values to 0-255
    r = constrain(r, 0, 255);
    g = constrain(g, 0, 255);
    b = constrain(b, 0, 255);

    // Convert RGB to a 32-bit hex value (0xRRGGBB)
    uint32_t hexColor = ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
    return hexColor;
}
long Leds::hueSaturationToColor(uint16_t hue, uint8_t saturation)
{
    // Convert hue to degrees (0-360)
    float hueDegrees = (hue / 65535.0) * 360.0;

    // Convert saturation to percentage (0-100)
    float saturationPercent = (saturation / 254.0) * 100.0;

    // Lightness is fixed at 50% for standard color conversion
    float lightness = 50.0;

    // Convert HSL to RGB
    float c = (1 - abs(2 * lightness / 100.0 - 1)) * saturationPercent / 100.0;
    float x = c * (1 - abs(fmod(hueDegrees / 60.0, 2) - 1));
    float m = lightness / 100.0 - c / 2.0;

    float r, g, b;
    if (hueDegrees < 60)
    {
        r = c;
        g = x;
        b = 0;
    }
    else if (hueDegrees < 120)
    {
        r = x;
        g = c;
        b = 0;
    }
    else if (hueDegrees < 180)
    {
        r = 0;
        g = c;
        b = x;
    }
    else if (hueDegrees < 240)
    {
        r = 0;
        g = x;
        b = c;
    }
    else if (hueDegrees < 300)
    {
        r = x;
        g = 0;
        b = c;
    }
    else
    {
        r = c;
        g = 0;
        b = x;
    }

    // Scale RGB values to 0-255 and add the m offset
    uint8_t red = (r + m) * 255;
    uint8_t green = (g + m) * 255;
    uint8_t blue = (b + m) * 255;

    // Pack RGB into a long value
    long color = ((long)red << 16) | ((long)green << 8) | blue;
    return color;
}
uint64_t Leds::colorToValue(String color)
{
    // Serial.printf("Get color value for [%s]\n", color);

    for (int i = 0; i < LED_NUM_COLORS; i++)
    {
        // Serial.printf("   checking i=[%d], color=[%s], value=[%s]\n", i, leds.colorValues[i][1], leds.colorValues[i][0]);
        if (colorValues[i][1] == color)
            return atol(colorValues[i][0].c_str());
    }
    return 0L;
}
String Leds::valueToColor(long val)
{
    for (int i = 0; i < LED_NUM_COLORS; i++)
    {
        if (atol(colorValues[i][0].c_str()) == val)
            return colorValues[i][1];
    }
    return "";
}
void Leds::fillRandom(int bri)
{
    for (int i = 0; i < getLEDCount(); i++)
    {
        int setColor = random(256) + (random(256) << 8) + (random(256) << 16);
        _leds[i] = setColor;
    }
    FastLED.setBrightness(bri);
    FastLED.show();
}
