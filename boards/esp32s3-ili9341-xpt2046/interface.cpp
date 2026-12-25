#include "hal/bright/bright.h"
#include "hal/device.h"
#include "hal/inputs/touch.h"
#include "idf/launcher_platform.h"
#include "powerSave.h"
#include <interface.h>

#define BTN_PIN 0
#define BTN_ACT LOW

static DeviceTouch touchCfg() {
    DeviceTouch cfg;
    // Matches Bruce esp32s3-ili9341 landscape (rotation 1) orientation
    // rotation:        0      1      2      3
    const bool swapXY[4] = {true, false, true, false};
    const bool mirrorX[4] = {true, false, false, true};
    const bool mirrorY[4] = {false, false, true, true};
    for (int i = 0; i < 4; i++) {
        cfg.SwapXY[i] = swapXY[i];
        cfg.MirrorX[i] = mirrorX[i];
        cfg.MirrorY[i] = mirrorY[i];
    }
    return cfg;
}

void _setup_gpio() {
    // Keep Touch CS and SD CS idle HIGH before display init
    pinMode(CYD28_TouchR_CS, OUTPUT);
    digitalWrite(CYD28_TouchR_CS, HIGH);
    pinMode(SDCARD_CS, OUTPUT);
    digitalWrite(SDCARD_CS, HIGH);
    pinMode(BTN_PIN, INPUT_PULLUP);
}

void _post_setup_gpio() {
    // Backlight PWM
    hal_bright_attach(TFT_BL);
    hal_bright_set(TFT_BL, bright);

    // Initialize XPT2046 on shared HSPI bus (xpt_shared_spi = true)
    if (!hal_touch_init(touchCfg(), 0, true)) {
        launcherConsolePrintf("Touch IC not Started\n");
    } else {
        launcherConsolePrintf("Touch IC Started\n");
    }
}

void _late_setup_gpio() {}

int getBattery() { return 0; }

void _setBrightness(uint8_t brightval) { hal_bright_set(TFT_BL, brightval); }

void InputHandler(void) {
    checkPowerSaveTime();
    PrevPress = false;
    NextPress = false;
    SelPress = false;
    AnyKeyPress = false;
    EscPress = false;

    static long tm = launcherMillis();
    if (launcherMillis() - tm > 200 || LongPress) {
        LTouchPoint t;
        if (hal_touch_read(touchCfg(), t)) {
            tm = launcherMillis();
            if (!hal_touch_apply(t)) return;
        }
    }

    if (digitalRead(BTN_PIN) == BTN_ACT) {
        if (!wakeUpScreen()) AnyKeyPress = true;
        else return;
        SelPress = true;
        long tmp = launcherMillis();
        while ((launcherMillis() - tmp) < 200 && digitalRead(BTN_PIN) == BTN_ACT);
    }
}

void powerOff() { esp_deep_sleep_start(); }

void reboot() { ESP.restart(); }
