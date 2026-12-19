// Display, touch, IMU, RTC, power chip, storage, for all three boards (board.h has the pins and what differs).
// Talks to the chips directly over I2C; the libraries are Arduino_GFX for the display and, on the 2.16 only,
// SensorLib for its CST9220 touch controller.
#include <Arduino.h>
#include <string.h>
#include <Wire.h>
#include <Preferences.h>
#include <esp_wifi.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include <esp32-hal-bt.h>
#include <Arduino_GFX_Library.h>
#include "board.h"
#if TOUCH_CST92XX
#include <TouchDrvCSTXXX.hpp>
#endif
#include "hal.h"
#include "../game/lcd.h"

namespace hal {

// ---------------------------------------------------------------------------------------
// I2C helpers
// ---------------------------------------------------------------------------------------
static bool wr(uint8_t addr, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}
static bool rd(uint8_t addr, uint8_t reg, uint8_t* buf, uint8_t n) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)addr, (int)n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

// ---------------------------------------------------------------------------------------
// display
// ---------------------------------------------------------------------------------------
static Arduino_DataBus* bus = nullptr;
#if PANEL_CO5300
static Arduino_CO5300* gfx = nullptr;   // the AMOLEDs: the 2.16 and the 1.8 V2 (the original 1.8 used SH8601)
#else
static Arduino_ST7789* gfx = nullptr;   // the LCD-1.83
#endif
static uint16_t* chunk = nullptr;        // DMA-capable scratch for the upscaler
static uint8_t* shown = nullptr;         // what the panel is showing (flush); taken from the PSRAM in begin()
static constexpr int LW = 184, LH = 224;
static constexpr int ROWS = 16;          // logical rows per chunk -> 32 physical rows (20 at 5/4)
static_assert(LW == lf::W && LH == lf::H && LW * 2 == GAME_PX_W && LH * 2 == GAME_PX_H, "touches are in the frame at 2x");
#if PIC_SCALE_5_4
static_assert(LW * 5 / 4 == PIC_W && LH * 5 / 4 == PIC_H && LW % 4 == 0 && LH % 4 == 0 && ROWS % 4 == 0, "the picture is the frame at 5/4");
#else
static_assert(LW * 2 == PIC_W && LH * 2 == PIC_H, "the picture is the frame at 2x");
#endif
static_assert(PIC_X0 >= 0 && PIC_Y0 >= 0 && PIC_X0 + PIC_W <= LCD_WIDTH && PIC_Y0 + PIC_H <= LCD_HEIGHT, "the game's picture must fit on the panel");
#ifndef LF_TOUCH_LOG
#define LF_TOUCH_LOG 0   // 1 = print raw touch coordinates to the Serial Monitor (max 4 lines/s while touching)
#endif

#ifndef TOUCH_KEEP_AWAKE
#define TOUCH_KEEP_AWAKE 0         // CST816: disable auto-sleep (reg 0xFE=1) + report continuously while touched (0xFA=0x40); board.h turns it on where needed
#endif
// Boards with TOUCH_HOLD (the 2.16's CST9220, the LCD-1.83's CST816): the controller is read by polling, and a read
// that lands between two of its own scans can come back empty while the finger is still down. A finger counts as
// lifted only once nothing has been read for this long (so a release is seen this much late, which no tap or drag
// notices; Waveshare's LCD-1.83 demo holds for 80 ms the same way). 0 = believe every empty read.
#ifndef TOUCH_HOLD_MS
#define TOUCH_HOLD_MS 70
#endif


#ifndef LF_CPU_MHZ_ON
#define LF_CPU_MHZ_ON 160   // screen on: 160 MHz is plenty for the game (it was 240)
#endif
static int lastBright = -1;   // -1 = never set, so the first request always goes through
static bool haveRtc = false;
static bool haveAxp = false;
#if TOUCH_CST92XX
static TouchDrvCST92xx cst;
static bool haveTouch = false;
#else
static uint8_t touchAddr = ADDR_CST816;
#endif

#if HAS_IO_EXPANDER
#ifdef EXIO_TP_RESET
// Just the touch chip's reset line (the display's is left alone): low, then high, and a moment for it to start.
static void expanderTouchReset() {
  uint8_t cfg = 0xFF, out = 0xFF;
  if (!rd(ADDR_TCA9554, 0x03, &cfg, 1)) return;
  rd(ADDR_TCA9554, 0x01, &out, 1);
  wr(ADDR_TCA9554, 0x03, cfg & ~EXIO_TP_RESET);
  wr(ADDR_TCA9554, 0x01, out & ~EXIO_TP_RESET); delay(20);
  wr(ADDR_TCA9554, 0x01, out | EXIO_TP_RESET); delay(50);
}
#endif
// Set (high) or clear (low) some of the IO expander's pins, making them outputs.
static void expanderSet(uint8_t mask, bool high) {
  uint8_t cfg = 0xFF, out = 0xFF;
  if (!rd(ADDR_TCA9554, 0x03, &cfg, 1)) return;
  rd(ADDR_TCA9554, 0x01, &out, 1);
  wr(ADDR_TCA9554, 0x01, high ? (out | mask) : (out & ~mask));
  wr(ADDR_TCA9554, 0x03, cfg & ~mask);
}
static void expanderReset() {
  // TCA9554: EXIO0..2 are reset lines for display / touch / peripherals. Pulse them low, then high.
  uint8_t cfg = 0xFF, out = 0xFF;
  if (!rd(ADDR_TCA9554, 0x03, &cfg, 1)) return;
  rd(ADDR_TCA9554, 0x01, &out, 1);
  wr(ADDR_TCA9554, 0x03, cfg & ~0x07);   // pins 0..2 -> outputs
  wr(ADDR_TCA9554, 0x01, out & ~0x07);   // low
  delay(20);
  wr(ADDR_TCA9554, 0x01, out | 0x07);    // high
  delay(50);
}
#endif

// Clock out 9 pulses on SCL and send a STOP so a slave left mid-transfer releases SDA.
static void i2cRecover() {
  pinMode(IIC_SDA, INPUT_PULLUP);
  pinMode(IIC_SCL, OUTPUT);
  for (int i = 0; i < 9; i++) {
    digitalWrite(IIC_SCL, LOW); delayMicroseconds(10);
    digitalWrite(IIC_SCL, HIGH); delayMicroseconds(10);
  }
  pinMode(IIC_SDA, OUTPUT);
  digitalWrite(IIC_SDA, LOW); delayMicroseconds(10);
  digitalWrite(IIC_SDA, HIGH); delayMicroseconds(10);
}

// WiFi and Bluetooth: never used, never on. Nothing in this firmware starts either radio, so neither is powered and
// nothing scans or advertises. This makes sure of it at every boot (should a library ever bring one up, it is
// stopped and its driver freed here) and says so in the boot log.
static void radiosOff() {
  const esp_err_t w = esp_wifi_stop();
  esp_wifi_deinit();
  bool bt = false;
#if defined(CONFIG_BT_ENABLED)
  bt = btStarted();
  if (bt) btStop();
#endif
  Serial.printf("[hal] radios: wifi %s, bluetooth %s\n", w == ESP_ERR_WIFI_NOT_INIT ? "off (never started)" : "stopped", bt ? "stopped" : "off (never started)");
}

#if TOUCH_KEEP_AWAKE
// CST816: no auto-sleep, and report continuously while touched. The chip only answers while it's awake (straight
// after a reset, or while touched), so it's checked by reading back.
static bool touchStayAwake(int tries) {
  bool okSleep = false, okMode = false;
  for (int t = 0; t < tries && !(okSleep && okMode); t++) {
    uint8_t v = 0;
    wr(ADDR_CST816, 0xFE, 0x01);   // no auto-sleep
    wr(ADDR_CST816, 0xFA, 0x40);   // report continuously while touched
    okSleep = rd(ADDR_CST816, 0xFE, &v, 1) && v == 0x01;
    okMode = rd(ADDR_CST816, 0xFA, &v, 1) && (v & 0x40);
    if (!(okSleep && okMode)) delay(10);
  }
  return okSleep && okMode;
}
#endif

void begin() {
  setCpuFrequencyMhz(LF_CPU_MHZ_ON);   // (it starts at 240)
  radiosOff();
  i2cRecover();
  Wire.begin(IIC_SDA, IIC_SCL);
  Wire.setClock(400000);
  Wire.setTimeOut(20);
  Serial.printf("[hal] board %s, panel %dx%d, game picture %dx%d at %d,%d\n", BOARD_NAME, LCD_WIDTH, LCD_HEIGHT, PIC_W, PIC_H, PIC_X0, PIC_Y0);
#if HAS_IO_EXPANDER
  expanderReset();
#endif

#if TOUCH_CST92XX
  // touch: CST9220, set up the way Waveshare's demo for this board does it (the driver pulses the reset pin itself;
  // the bus is already up, so it isn't given the pins again). Turned to match the picture (LCD_MADCTL).
  cst.setPins(TP_RST, TP_INT);
  for (int tries = 0; tries < 3 && !haveTouch; tries++) haveTouch = cst.begin(Wire, CST92XX_SLAVE_ADDRESS);
  if (haveTouch) {
    cst.setMaxCoordinates(LCD_WIDTH, LCD_HEIGHT);
    cst.setSwapXY(TOUCH_SWAP_XY);
    cst.setMirrorXY(TOUCH_MIRROR_X, TOUCH_MIRROR_Y);
    Serial.printf("[hal] touch @0x%02X ok (%s)\n", CST92XX_SLAVE_ADDRESS, cst.getModelName());
  } else {
    Serial.println("[hal] touch not answering");
  }
#else
  // touch: CST816 / FT3168, left at its power-on defaults (except TOUCH_KEEP_AWAKE, below). Find which address answers.
#ifdef TP_RST
  pinMode(TP_RST, OUTPUT);   // (its reset line is a plain pin on this board)
  digitalWrite(TP_RST, LOW); delay(20);
  digitalWrite(TP_RST, HIGH);
#endif
  delay(50);
  {
    uint8_t probe = 0;
    if (rd(ADDR_CST816, 0x02, &probe, 1)) { touchAddr = ADDR_CST816; Serial.println("[hal] touch @0x15 ok (defaults)"); }
    else if (rd(ADDR_FT3168, 0x02, &probe, 1)) { touchAddr = ADDR_FT3168; Serial.println("[hal] touch @0x38 ok (defaults)"); }
    else Serial.println("[hal] touch not answering");
#if TOUCH_KEEP_AWAKE
    const bool ok = touchStayAwake(5);
    Serial.printf("[hal] touch stay-awake and continuous reports %s\n", ok ? "ok" : "NOT SET");
#endif
#if LF_LIGHT_SLEEP
    pinMode(TP_INT, INPUT_PULLUP);   // the touch chip pulls this low when touched: it wakes the sleeping processor (lightNap)
    pinMode(0, INPUT_PULLUP);        // BOOT
#endif
  }
#endif

  // display (reset: its own pin, except on the AMOLED-1.8 where it's on the IO expander above)
#if PANEL_CO5300
  bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3);
  gfx = new Arduino_CO5300(bus, LCD_RESET, 0, LCD_WIDTH, LCD_HEIGHT, LCD_COL_OFFSET, 0, 0, 0);
#else
  pinMode(LCD_BL, OUTPUT);
  digitalWrite(LCD_BL, LOW);   // backlight off until the first picture is up
  bus = new Arduino_ESP32SPI(LCD_DC, LCD_CS, LCD_SCLK, LCD_MOSI);
  gfx = new Arduino_ST7789(bus, LCD_RESET, 0, true /* IPS */, LCD_WIDTH, LCD_HEIGHT, LCD_COL_OFFSET, LCD_ROW_OFFSET, 0, 0);
#endif
  if (!gfx->begin()) Serial.println("[hal] gfx->begin() failed");
#ifdef LCD_MADCTL
  bus->beginWrite();
  bus->writeC8D8(0x36, LCD_MADCTL);
  bus->endWrite();
#endif
  gfx->fillScreen(0x0000);
#if PANEL_CO5300
  gfx->setBrightness(0);
#endif
  chunk = (uint16_t*)heap_caps_malloc((size_t)PIC_W * ROWS * 2 * sizeof(uint16_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  if (!chunk) Serial.println("[hal] out of DMA memory for display chunk!");
  // The copy of the picture on the panel (flush) lives in the 8 MB PSRAM, not the internal RAM: that is short, and the
  // audio channel and this chunk need the DMA-capable part of it. (As a 41 KB static it left the AMOLED-1.8 with none
  // for the audio channel once v1.1.3's YEET buffers were added: no sound at all.) Internal RAM only if there is no PSRAM.
  shown = (uint8_t*)heap_caps_calloc((size_t)LW * LH, 1, MALLOC_CAP_SPIRAM);
  if (!shown) shown = (uint8_t*)heap_caps_calloc((size_t)LW * LH, 1, MALLOC_CAP_INTERNAL);
  if (!shown) Serial.println("[hal] out of memory for the copy of the picture!");
  // So do the game's own big scratch buffers (bigNew, lcd.h): each is taken from the PSRAM the first time it's used.
  lf::bigAllocHook = [](size_t n) -> void* { return heap_caps_calloc(n, 1, MALLOC_CAP_SPIRAM); };

  // IMU: QMI8658. The game no longer uses motion, so the chip is put to sleep and never read. (It keeps its
  // settings across a reset of the ESP32, so one left running by older firmware is switched off here.)
  uint8_t id = 0;
  uint8_t imuAddr = ADDR_QMI8658;
  if (!(rd(imuAddr, 0x00, &id, 1) && id == 0x05)) { imuAddr = 0x6A; if (!rd(imuAddr, 0x00, &id, 1)) id = 0; }
  if (id == 0x05) {
    wr(imuAddr, 0x08, 0x00);  // CTRL7: accelerometer and gyroscope off
    wr(imuAddr, 0x02, 0x41);  // CTRL1: bit 0 = sensor disable (its internal oscillator stops)
  }
  Serial.printf("[hal] imu %s\n", id == 0x05 ? "off" : "missing");
#if LF_RAILS_OFF
  {   // the ES7210 microphone chip (I2C 0x40): never used by the game, so powered down (Espressif's es7210 stop sequence)
    uint8_t m = 0;
    const bool mic = rd(0x40, 0x06, &m, 1);
    if (mic) {
      wr(0x40, 0x4B, 0xFF); wr(0x40, 0x4C, 0xFF);   // mic 1-2 / 3-4 power off
      wr(0x40, 0x40, 0xC0);                         // analog off
      wr(0x40, 0x01, 0x7F);                         // clocks off
      wr(0x40, 0x06, 0x07);                         // power down
    }
    Serial.printf("[hal] mic chip %s\n", mic ? "off" : "missing");
  }
#endif

  // Power manager AXP2101: turn on battery detection + voltage measuring so the fuel gauge works
  {
    uint8_t v = 0;
    if (rd(ADDR_AXP2101, 0x68, &v, 1)) { wr(ADDR_AXP2101, 0x68, v | 0x01); haveAxp = true; }
    if (haveAxp && rd(ADDR_AXP2101, 0x30, &v, 1)) wr(ADDR_AXP2101, 0x30, v | 0x01);
    if (haveAxp && rd(ADDR_AXP2101, 0x41, &v, 1)) wr(ADDR_AXP2101, 0x41, v | 0x08);   // PWR key short-press flag
    if (haveAxp) wr(ADDR_AXP2101, 0x49, 0x08);                                          // clear any stale press
#if LF_RAILS_OFF
    // Of the AXP2101's outputs this board only uses DCDC1 (VCC3V3: processor, screen, touch, speaker amp) and ALDO1
    // (A3V3: the ES8311 and ES7210 sound chips); per Waveshare's schematic the rest go nowhere (ALDO4 only to an
    // unfitted resistor), but may be on from power-up, each wasting a little. Off: DCDC2-4 (reg 0x80 bits 1-3; DCDC1
    // and DCDC5 untouched), ALDO2-4, BLDO1-2, CPUSLDO, DLDO1 (reg 0x90 bits 1-7; ALDO1 kept), DLDO2 (reg 0x91 bit 0).
    if (haveAxp) {
      if (rd(ADDR_AXP2101, 0x80, &v, 1)) wr(ADDR_AXP2101, 0x80, v & ~0x0E);
      if (rd(ADDR_AXP2101, 0x90, &v, 1)) wr(ADDR_AXP2101, 0x90, v & 0x01);
      if (rd(ADDR_AXP2101, 0x91, &v, 1)) wr(ADDR_AXP2101, 0x91, v & ~0x01);
    }
#endif
    Serial.printf("[hal] power chip %s\n", haveAxp ? "ok" : "missing");
    { lf::Platform::PowerStats ps; static EspPlatform probe; probe.powerStats(ps); }   // (notes the battery at start)
  }

  // RTC: PCF85063 - make sure it is running in 24h mode
  uint8_t c1 = 0;
  if (rd(ADDR_PCF85063, 0x00, &c1, 1)) {
    c1 &= ~((1 << 5) | (1 << 1));   // STOP = 0, 24h mode
    wr(ADDR_PCF85063, 0x00, c1);
    haveRtc = true;
  }
  Serial.printf("[hal] rtc %s\n", haveRtc ? "ok" : "missing");
#if LF_AUDIO
  audioBegin();
#else
  Serial.println("[hal] audio disabled (LF_AUDIO=0)");
#endif
  // What is left once everything has started. The audio channel and the screen need DMA-capable internal RAM, and
  // every static buffer in the game comes out of the same internal RAM: this line shows how close it is.
  Serial.printf("[hal] memory: internal %u free (largest DMA block %u), PSRAM %u free\n",
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA),
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
}

// Screen off: the panel controller is put to sleep too (brightness 0 alone leaves it scanning its memory), and the
// processor drops to 80 MHz, plenty for the screen-off loop (160 MHz with the screen on). (The APB bus stays at 80 MHz, so I2S, SPI and
// I2C keep their speeds.) Waking reverses both before the next picture is sent.
static int pwTouchLp = -1;   // (POWER page) the touch chip's doze scan window << 8 | frequency, read back
static int pwTouch = 0;   // (POWER page) the touch chip with the screen off: 0 not yet, 1 dozing (confirmed), 2 told to doze but
                          // didn't answer, 3 powered down
static bool shownValid = false;   // (flush: false makes the next one send the whole picture)
bool screenPower(bool on, bool touchOff) {
  static bool isOn = true;
  if (!gfx || on == isOn) return false;
  isOn = on;
  bool restarted = false;
#if HAS_IO_EXPANDER && LF_PANEL_POWER_OFF
  // AMOLED-1.8: dark, the panel's own power (DSI_PWR_EN) is switched off after it's put to sleep, and its reset held
  // low. Waking: power on, a reset, and the panel's whole start-up again (its picture memory is gone, so the next
  // flush sends everything, and the brightness is set again).
  if (on) {
    setCpuFrequencyMhz(LF_CPU_MHZ_ON);
    expanderSet(EXIO_PANEL_PWR, true); delay(20);
    expanderSet(EXIO_LCD_RESET, true); delay(20);
    expanderSet(EXIO_LCD_RESET, false); delay(20);
    expanderSet(EXIO_LCD_RESET, true); delay(50);
    gfx->begin(GFX_SKIP_DATABUS_BEGIN);
    gfx->setBrightness(0); lastBright = 0;
    shownValid = false; restarted = true;
  } else {
    gfx->displayOff();
    expanderSet(EXIO_LCD_RESET, false);
    expanderSet(EXIO_PANEL_PWR, false);
    setCpuFrequencyMhz(80);
  }
#else
  if (on) { setCpuFrequencyMhz(LF_CPU_MHZ_ON); gfx->displayOn(); }
  else { gfx->displayOff(); setCpuFrequencyMhz(80); }
#endif
#if TOUCH_KEEP_AWAKE && TOUCH_SLEEP_SCREEN_OFF
  // The touch chip: with the screen off it only has to notice a touch, so it's allowed to fall asleep (it wakes
  // itself when touched). Screen on, it's told to stay awake again; woken by a button it's asleep and won't answer,
  // so then it's reset first, as at start-up.
  if (!on) {
#if LF_TOUCH_DEEP
    if (touchOff) { wr(ADDR_CST816, 0xE5, 0x03); pwTouch = 3; }   // deep sleep: only a reset brings it back (below)
    else
#endif
    {
#if defined(LF_TOUCH_LP_WIN) && LF_TOUCH_LP_WIN
      wr(ADDR_CST816, 0xF6, LF_TOUCH_LP_WIN);    // LpScanWin: doze scan window
#endif
#if defined(LF_TOUCH_LP_FREQ) && LF_TOUCH_LP_FREQ
      wr(ADDR_CST816, 0xF7, LF_TOUCH_LP_FREQ);   // LpScanFreq: doze scan rate
#endif
      uint8_t w = 0, f = 0;
      pwTouchLp = rd(ADDR_CST816, 0xF6, &w, 1) && rd(ADDR_CST816, 0xF7, &f, 1) ? (w << 8 | f) : -1;
      uint8_t v = 0xFF; wr(ADDR_CST816, 0xFE, 0x00); pwTouch = rd(ADDR_CST816, 0xFE, &v, 1) && v == 0x00 ? 1 : 2;
    }
  }
  else if (!touchStayAwake(2)) {
    digitalWrite(TP_RST, LOW); delay(20);
    digitalWrite(TP_RST, HIGH); delay(50);
    if (!touchStayAwake(5)) Serial.println("[hal] touch stay-awake NOT SET after waking");
  }
#elif HAS_IO_EXPANDER && defined(EXIO_TP_RESET) && TOUCH_SLEEP_SCREEN_OFF && !TOUCH_CST92XX
  // AMOLED-1.8: the touch chip runs at its defaults and dozes by itself, and a dozing chip doesn't answer, so it's
  // reset first (awake for a moment) to be told anything. Put out with a button: powered right down (CST816 0xE5,
  // FT3168 0xA5), and reset again when the screen comes back. Timed out: a CST816's doze scan is made lighter.
  static bool deep = false;
  if (!on) {
    expanderTouchReset();
#if LF_TOUCH_DEEP
    if (touchOff) {
      wr(touchAddr, touchAddr == ADDR_CST816 ? 0xE5 : 0xA5, 0x03);
      deep = true; pwTouch = 3;
    } else
#endif
    {
      pwTouch = 1; pwTouchLp = -1;
      if (touchAddr == ADDR_CST816) {
#if defined(LF_TOUCH_LP_WIN) && LF_TOUCH_LP_WIN
        wr(ADDR_CST816, 0xF6, LF_TOUCH_LP_WIN);
#endif
#if defined(LF_TOUCH_LP_FREQ) && LF_TOUCH_LP_FREQ
        wr(ADDR_CST816, 0xF7, LF_TOUCH_LP_FREQ);
#endif
        uint8_t w = 0, f = 0;
        const bool got = rd(ADDR_CST816, 0xF6, &w, 1) && rd(ADDR_CST816, 0xF7, &f, 1);
        pwTouchLp = got ? (w << 8 | f) : -1;
        pwTouch = got ? 1 : 2;
      }
    }
  } else if (deep) {
    expanderTouchReset();
    deep = false;
  }
#endif
  Serial.printf("[hal] screen %s, cpu %lu MHz\n", on ? "on" : "off (panel asleep)", (unsigned long)getCpuFrequencyMhz());
  return restarted;
}

// Screen off: the processor sleeps (light sleep: everything is kept, it carries on where it stopped) until `ms` have
// passed, the touch chip pulls its line low, or BOOT is pressed. Not on USB power (the battery isn't in use, and
// sleeping drops the USB serial port, which gets in the way of flashing), nor while a sound is playing.
// (counted for the POWER page: EspPlatform::powerStats)
static uint64_t pwAsleepUs = 0;
static uint32_t pwNaps = 0, pwNapsTouch = 0, pwNapsButton = 0, pwSkipUsb = 0, pwSkipSound = 0, pwSkipButton = 0;
static bool pwUsb = false;
static int pwPmu = -1;
static uint32_t pwPmuFail = 0;   // times the power chip didn't answer the USB check
static bool pwUnplugged = false; // USB power has just gone: the battery's starting point is taken again (powerStats)
static void battNote();
int lightNap(uint32_t ms, bool touchWakes) {
#if LF_LIGHT_SLEEP
  static uint32_t lastChk = 0;
  static bool onUsb = true;
  if (!lastChk || ::millis() - lastChk > 5000) {   // AXP2101 status 1, bit 5: power is coming in over USB
    lastChk = ::millis() | 1;
    uint8_t st = 0;
    const bool got = haveAxp && rd(ADDR_AXP2101, 0x00, &st, 1);
    // (A read that fails is not "on USB": it used to count as that, and every failure then cost 5 s awake. The last
    // good answer stands; failures are counted for the Battery page.)
    if (got) {
      const bool was = onUsb;
      pwPmu = st; onUsb = (st & 0x20) != 0;
      if (was && !onUsb) { pwUnplugged = true; battNote(); }
    } else pwPmuFail++;
    pwUsb = onUsb;
  }
  if (onUsb) { pwSkipUsb++; return 0; }
  if (!audioIdle()) { pwSkipSound++; return 0; }
  if (digitalRead(0) == LOW) { pwSkipButton++; return 0; }
  // (the touch line is only listened to if it's resting high now: one stuck low would wake the processor for ever)
  const bool armTouch = touchWakes && digitalRead(TP_INT) == HIGH;
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  esp_sleep_enable_timer_wakeup((uint64_t)ms * 1000ull);
  gpio_wakeup_enable(GPIO_NUM_0, GPIO_INTR_LOW_LEVEL);
  if (armTouch) gpio_wakeup_enable((gpio_num_t)TP_INT, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();
  const int64_t sleptAt = esp_timer_get_time();
  esp_light_sleep_start();
  pwAsleepUs += (uint64_t)(esp_timer_get_time() - sleptAt); pwNaps++;
  const esp_sleep_wakeup_cause_t why = esp_sleep_get_wakeup_cause();
  gpio_wakeup_disable(GPIO_NUM_0);
  if (armTouch) gpio_wakeup_disable((gpio_num_t)TP_INT);
  if (why != ESP_SLEEP_WAKEUP_GPIO) return 1;
  if (digitalRead(0) == LOW) { pwNapsButton++; return 3; }
  if (armTouch) { pwNapsTouch++; return 2; }
  return 1;
#else
  (void)ms; (void)touchWakes;
  return 0;
#endif
}

void setBrightness(uint8_t level) {
  if (!gfx || level == lastBright) return;
  lastBright = level;
#if PANEL_CO5300
  gfx->setBrightness(level);
#else
  analogWrite(LCD_BL, level);   // the LCD's backlight: PWM duty 0..255
#endif
}

#if PIC_SCALE_5_4
// 5/4 scaling: every 4x4 block of frame pixels becomes 5x5 panel pixels, each a blend of the (up to) two frame
// pixels it covers along each axis, weighted by how much of each. A block never borrows from its neighbours, so the
// changed rectangle only has to be widened to whole blocks. The dot matrix is lined up with the blocks (a dot is
// one block: 3 lit + 1 gap), so every dot comes out the same: 3 3/4 px lit and a clean 1 px gap.
static constexpr uint8_t kTapA[5] = {0, 0, 1, 2, 3}, kTapB[5] = {0, 1, 2, 3, 3}, kWB[5] = {0, 3, 2, 1, 0};   // weight of B in quarters (A gets the rest)
static_assert(lf::DOT == 4 && lf::MX % 4 == 0 && lf::MY % 4 == 0, "the dot matrix must line up with the 4x4 blocks");
// a colour with its 3 fields spread apart, so weighted sums (weights adding to 16) can't spill into each other
static inline uint32_t spread565(uint16_t c) { return ((uint32_t)c | ((uint32_t)c << 16)) & 0x07E0F81Fu; }
static inline uint16_t pack565(uint32_t v) { v &= 0x07E0F81Fu; return (uint16_t)(v | (v >> 16)); }
#endif

// Only what changed since the last flush is sent: the frame is compared, band by band (16 rows), with a copy of what
// the panel is showing, and inside a changed band only the rows and columns that differ go out (most frames only
// the fella moves, a small rectangle). A palette change repaints everything. The copy costs 41 KB of RAM (`shown`,
// in the PSRAM: see begin()); comparing it is a few memcmp calls, far cheaper than fingerprinting every byte, and much
// less goes over the bus.
static uint16_t shownPal[4];

void flush(const uint8_t* frame, const uint16_t* pal) {
  if (!gfx || !chunk || !shown) return;
  const bool all = !shownValid || memcmp(shownPal, pal, sizeof shownPal) != 0;
  if (all) {   // a panel bigger than the game's picture: the rest of it is plain LCD background
    const int x0 = PIC_X0, y0 = PIC_Y0, x1 = x0 + PIC_W, y1 = y0 + PIC_H;
    if (y0 > 0) gfx->fillRect(0, 0, LCD_WIDTH, y0, pal[0]);
    if (y1 < LCD_HEIGHT) gfx->fillRect(0, y1, LCD_WIDTH, LCD_HEIGHT - y1, pal[0]);
    if (x0 > 0) gfx->fillRect(0, y0, x0, PIC_H, pal[0]);
    if (x1 < LCD_WIDTH) gfx->fillRect(x1, y0, LCD_WIDTH - x1, PIC_H, pal[0]);
  }
#if PIC_SCALE_5_4
  const uint32_t sp[4] = {spread565(pal[0]), spread565(pal[1]), spread565(pal[2]), spread565(pal[3])};
#endif
  for (int ly = 0; ly < LH; ly += ROWS) {
    const uint8_t* src = frame + ly * LW;
    uint8_t* old = shown + ly * LW;
    int x0 = 0, x1 = LW - 1, r0 = 0, r1 = ROWS - 1;
    if (!all) {
      if (memcmp(src, old, (size_t)LW * ROWS) == 0) continue;   // this band hasn't changed
      x0 = LW; x1 = -1; r0 = ROWS; r1 = -1;
      for (int r = 0; r < ROWS; r++) {
        const uint8_t* a = src + r * LW;
        const uint8_t* b = old + r * LW;
        if (memcmp(a, b, LW) == 0) continue;
        if (r < r0) r0 = r;
        r1 = r;
        int i = 0; while (a[i] == b[i]) i++;          // (the row differs somewhere, so both scans stop inside it)
        int j = LW - 1; while (a[j] == b[j]) j--;
        if (i < x0) x0 = i;
        if (j > x1) x1 = j;
      }
    }
    memcpy(old, src, (size_t)LW * ROWS);
#if PIC_SCALE_5_4
    // widen the changed rectangle to whole 4x4 blocks, then blend each block into 5x5 panel pixels
    x0 &= ~3; x1 |= 3; r0 &= ~3; r1 |= 3;
    const int pw = (x1 - x0 + 1) * 5 / 4, ph = (r1 - r0 + 1) * 5 / 4;
    for (int py = 0; py < ph; py++) {
      const int by = r0 + (py / 5) * 4, j = py % 5;
      const uint8_t* ra = src + (by + kTapA[j]) * LW + x0;
      const uint8_t* rb = src + (by + kTapB[j]) * LW + x0;
      const uint32_t wyb = kWB[j], wya = 4 - wyb;
      uint16_t* d = chunk + py * pw;
      for (int px = 0; px < pw; px++) {
        const int bx = (px / 5) * 4, i = px % 5;
        const uint8_t a0 = ra[bx + kTapA[i]] & 3, a1 = ra[bx + kTapB[i]] & 3, b0 = rb[bx + kTapA[i]] & 3, b1 = rb[bx + kTapB[i]] & 3;
        if (a0 == a1 && a0 == b0 && a0 == b1) { d[px] = pal[a0]; continue; }
        const uint32_t wxb = kWB[i], wxa = 4 - wxb;
        d[px] = pack565((sp[a0] * (wxa * wya) + sp[a1] * (wxb * wya) + sp[b0] * (wxa * wyb) + sp[b1] * (wxb * wyb)) >> 4);
      }
    }
    gfx->draw16bitRGBBitmap(PIC_X0 + x0 * 5 / 4, PIC_Y0 + (ly + r0) * 5 / 4, chunk, pw, ph);
#else
    // expand the changed rectangle to physical RGB565 (2x2 per logical pixel); always even coordinates and sizes
    const int w = x1 - x0 + 1, h = r1 - r0 + 1, pw = w * 2;
    for (int r = 0; r < h; r++) {
      const uint8_t* s = src + (r0 + r) * LW + x0;
      uint16_t* d0 = chunk + (r * 2) * pw;
      uint16_t* d1 = d0 + pw;
      for (int x = 0; x < w; x++) {
        const uint16_t c = pal[s[x] & 3];
        d0[x * 2] = d0[x * 2 + 1] = d1[x * 2] = d1[x * 2 + 1] = c;
      }
    }
    gfx->draw16bitRGBBitmap(PIC_X0 + x0 * 2, PIC_Y0 + (ly + r0) * 2, chunk, pw, h * 2);
#endif
  }
  memcpy(shownPal, pal, sizeof shownPal);
  shownValid = true;
}

// ---------------------------------------------------------------------------------------
// touch. touchRaw() reads the controller (panel coordinates); readTouch() hands the game a spot in its own 368x448
// space: the picture's place and size on the panel are undone, and a touch on the border around the picture counts
// as its nearest edge.
// ---------------------------------------------------------------------------------------
#if TOUCH_CST92XX
// CST9220: the first finger, already turned to match the picture by the driver.
static bool touchRaw(int& x, int& y) {
  int16_t xs[8], ys[8];   // (the driver fills one entry per finger it reports: 2 at most)
  if (!haveTouch || cst.getPoint(xs, ys, cst.getSupportTouchPoint()) == 0) return false;
  x = xs[0]; y = ys[0];
  return true;
}
#else
// CST816 / FT3168: plain read. Regs 0x02.. = finger count, X high, X low, Y high, Y low (same layout on both).
// Coordinates are used exactly as the controller reports them.
static bool touchRaw(int& x, int& y) {
  uint8_t b[5];
  if (!rd(touchAddr, 0x02, b, 5) || (b[0] & 0x0F) == 0) return false;
  x = ((b[1] & 0x0F) << 8) | b[2];
  y = ((b[3] & 0x0F) << 8) | b[4];
  return true;
}
#endif

bool readTouch(int& x, int& y) {
  static int lx = 0, ly = 0;
  int rx = 0, ry = 0;
  const bool got = touchRaw(rx, ry);
  if (got) { lx = rx; ly = ry; }
#if TOUCH_HOLD
  static bool seen = false;
  static uint32_t seenMs = 0;
  if (got) { seen = true; seenMs = ::millis(); }
  else if (!seen || ::millis() - seenMs > (uint32_t)TOUCH_HOLD_MS) { seen = false; return false; }
#else
  if (!got) return false;
#endif
#if LF_TOUCH_LOG
  static uint32_t lastLog = 0;
  if (::millis() - lastLog > 250) { lastLog = ::millis(); Serial.printf("[touch] %d,%d\n", lx, ly); }   // panel coords
#endif
  x = (lx - PIC_X0) * GAME_PX_W / PIC_W;
  y = (ly - PIC_Y0) * GAME_PX_H / PIC_H;
  if (x < 0) x = 0;
  if (y < 0) y = 0;
  if (x > GAME_PX_W - 1) x = GAME_PX_W - 1;
  if (y > GAME_PX_H - 1) y = GAME_PX_H - 1;
  return true;
}

// ---------------------------------------------------------------------------------------
// EspPlatform
// ---------------------------------------------------------------------------------------
static uint8_t bcd2bin(uint8_t v) { return (uint8_t)((v >> 4) * 10 + (v & 0x0F)); }
static uint8_t bin2bcd(uint8_t v) { return (uint8_t)(((v / 10) << 4) | (v % 10)); }

uint32_t EspPlatform::millis() { return ::millis(); }

bool EspPlatform::rtcGet(lf::DateTime& dt) {
  if (!haveRtc) return false;
  uint8_t r[7];
  if (!rd(ADDR_PCF85063, 0x04, r, 7)) return false;
  if (r[0] & 0x80) return false;   // oscillator-stop flag: time is not trustworthy
  dt.second = bcd2bin(r[0] & 0x7F);
  dt.minute = bcd2bin(r[1] & 0x7F);
  dt.hour = bcd2bin(r[2] & 0x3F);
  dt.day = bcd2bin(r[3] & 0x3F);
  dt.month = bcd2bin(r[5] & 0x1F);
  dt.year = (uint16_t)(2000 + bcd2bin(r[6]));
  if (dt.year < 2025 || dt.month < 1 || dt.month > 12 || dt.day < 1 || dt.day > 31 || dt.hour > 23 || dt.minute > 59) return false;
  return true;
}

void EspPlatform::rtcSet(const lf::DateTime& dt) {
  if (!haveRtc) return;
  uint32_t days = lf::toEpoch(dt) / 86400u;       // 2000-01-01 was a Saturday (=6)
  uint8_t wd = (uint8_t)((days + 6) % 7);
  Wire.beginTransmission(ADDR_PCF85063);
  Wire.write(0x04);
  Wire.write(bin2bcd(dt.second) & 0x7F);           // also clears the oscillator-stop flag
  Wire.write(bin2bcd(dt.minute));
  Wire.write(bin2bcd(dt.hour));
  Wire.write(bin2bcd(dt.day));
  Wire.write(wd);
  Wire.write(bin2bcd(dt.month));
  Wire.write(bin2bcd((uint8_t)(dt.year - 2000)));
  Wire.endTransmission();
}

// PWR key (via the AXP2101's short-press flag), the BOOT button (GPIO0, active low) or, where the board has one,
// the extra user key: one event per press.
bool EspPlatform::powerButton() {
  static bool pinReady = false, bootWas = false;
  static uint32_t lastPoll = 0;
  bool pressed = false;
#ifdef KEY_PIN
  static bool keyWas = false;
  if (!pinReady) pinMode(KEY_PIN, INPUT_PULLUP);
  const bool key = digitalRead(KEY_PIN) == LOW;
  if (key && !keyWas) pressed = true;
  keyWas = key;
#endif
  if (!pinReady) { pinMode(0, INPUT_PULLUP); pinReady = true; }
  const bool boot = digitalRead(0) == LOW;
  if (boot && !bootWas) pressed = true;
  bootWas = boot;
  // The PWR key is asked for once a second (it was 12 times a second): the power chip latches a short press until
  // it is read, so none is missed; the screen just answers the PWR key up to a second late. BOOT and the user key
  // above are plain pins, read every frame at no cost.
  if (haveAxp && ::millis() - lastPoll >= 1000) {
    lastPoll = ::millis();
    uint8_t st = 0;
    if (rd(ADDR_AXP2101, 0x49, &st, 1) && (st & 0x08)) { wr(ADDR_AXP2101, 0x49, 0x08); pressed = true; }
  }
  return pressed;
}

// Battery, from the AXP2101's fuel gauge (switched on in begin()). Read at most every 2 s.
//   reg 0x00 bit 3: a battery is connected;  reg 0xA4: charge left, 0..100 %;  reg 0x01 bits 6-5: 01 = charging
static int battPct = -1;
static bool battChg = false;
// Battery care: the charger's target voltage (reg 0x64 bits 2-0: 1 = 4.0 V, 2 = 4.1 V, 3 = 4.2 V, the chip's default)
// is 4.1 V, which leaves a cell at roughly LF_CARE_FULL_PCT on the chip's gauge instead of held at 100% on a charger
// all night. The percentage then reads that level as 100 (a "charge done" report from the chip counts as 100 too), so
// a player sees a full battery. With care off the charger goes back to 4.2 V and the real level shows.
#ifndef LF_CARE_FULL_PCT
#define LF_CARE_FULL_PCT 85
#endif
static bool battCare = true;
static uint32_t battLast = 0;
static bool battFirst = true;
static void battPoll() {
  if (!haveAxp || (!battFirst && ::millis() - battLast < 2000)) return;
  battFirst = false; battLast = ::millis();
  uint8_t st = 0, pct = 0, chg = 0;
  if (!rd(ADDR_AXP2101, 0x00, &st, 1) || !(st & 0x08) || !rd(ADDR_AXP2101, 0xA4, &pct, 1)) { battPct = -1; battChg = false; return; }
  if (pct > 100) pct = 100;
  const bool gotChg = rd(ADDR_AXP2101, 0x01, &chg, 1);
  battChg = gotChg && ((chg >> 5) & 3) == 1;
  if (battCare) {
    const bool done = gotChg && (chg & 7) == 4 && (st & 0x20);   // charge done, with USB power still coming in
    const int scaled = pct * 100 / LF_CARE_FULL_PCT;
    battPct = done ? 100 : scaled > 100 ? 100 : scaled;
  } else battPct = pct;
}
void EspPlatform::setBatteryCare(bool on) {
  battCare = on;
  uint8_t v = 0;
  if (haveAxp && rd(ADDR_AXP2101, 0x64, &v, 1)) wr(ADDR_AXP2101, 0x64, (v & ~0x07) | (on ? 2 : 3));
  battFirst = true;   // read the level again at once
  Serial.printf("[hal] battery care %s\n", on ? "on (4.1 V)" : "off (4.2 V)");
}
// The Battery page's starting point: the level when the device started, taken again whenever USB power is unplugged,
// so "% an hour" is always measured over time actually spent on the battery.
static int battStart = -1; static uint32_t battStartS = 0;
static void battNote() {
  if (!pwUnplugged) return;
  pwUnplugged = false;
  battPoll();
  if (battPct >= 0) { battStart = battPct; battStartS = (uint32_t)(esp_timer_get_time() / 1000000); }
}
int EspPlatform::batteryPercent() { battPoll(); return battPct; }
bool EspPlatform::nightByDefault() { return PANEL_CO5300 != 0; }   // an AMOLED lights only what's bright: NIGHT (black background) is the cheap one
bool EspPlatform::powerStats(lf::Platform::PowerStats& s) {
  battPoll();
  const uint32_t up = (uint32_t)(esp_timer_get_time() / 1000000);
  if (battStart < 0 && battPct >= 0) { battStart = battPct; battStartS = up; }
  s.pmuFail = pwPmuFail;
  s.upS = up; s.asleepS = (uint32_t)(pwAsleepUs / 1000000);
  s.naps = pwNaps; s.napsTouch = pwNapsTouch; s.napsButton = pwNapsButton;
  s.skipUsb = pwSkipUsb; s.skipSound = pwSkipSound; s.skipButton = pwSkipButton;
  { uint8_t a = 0, b = 0; s.rails = haveAxp && rd(ADDR_AXP2101, 0x80, &a, 1) && rd(ADDR_AXP2101, 0x90, &b, 1) ? (a << 8 | b) : -1; }
  { uint8_t m = 0; s.dcdcMode = haveAxp && rd(ADDR_AXP2101, 0x81, &m, 1) ? m : -1; }
  { uint8_t h = 0, l = 0; s.battMv = haveAxp && rd(ADDR_AXP2101, 0x34, &h, 1) && rd(ADDR_AXP2101, 0x35, &l, 1) ? ((h & 0x3F) << 8 | l) : -1; }
  s.touch = pwTouch; s.touchLp = pwTouchLp;
  s.usb = pwUsb; s.pmuStatus = pwPmu; s.cpuMhz = (int)getCpuFrequencyMhz();
  s.battStart = battStart; s.battStartS = battStartS;
  return true;
}
bool EspPlatform::batteryCharging() { battPoll(); return battChg; }
// AXP2101 status 1, bit 5: power is coming in over USB. A read that fails keeps the last good answer.
bool EspPlatform::usbPower() {
  static bool was = false;
  uint8_t st = 0;
  if (haveAxp && rd(ADDR_AXP2101, 0x00, &st, 1)) was = (st & 0x20) != 0;
  return was;
}

static Preferences prefs;

// The save lives in NVS namespace "lilfella".
static const char* const NVS_NS = "lilfella";

bool EspPlatform::loadSave(void* buf, uint32_t len) {
  if (!prefs.begin(NVS_NS, true)) return false;
  bool ok = prefs.getBytesLength("save") == len && prefs.getBytes("save", buf, len) == len;
  prefs.end();
  return ok;
}

bool EspPlatform::storeSave(const void* buf, uint32_t len) {
  if (!prefs.begin(NVS_NS, false)) return false;
  bool ok = prefs.putBytes("save", buf, len) == len;
  prefs.end();
  return ok;
}

void EspPlatform::playSound(lf::Sound s, uint8_t volume) { audioPlay(s, volume); }
uint32_t EspPlatform::randomSeed() { return esp_random(); }

}  // namespace hal
