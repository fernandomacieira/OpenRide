#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Fonts/FreeSans9pt7b.h>
#include <USB.h>
#include <USBMIDI.h>
#include <esp_chip_info.h>

#include "ConfigurationPage.h"
#include "HomePage.h"

#if ARDUINO_USB_MODE
#error "Select Tools > USB Mode > USB-OTG (TinyUSB) to build OpenRide USB MIDI."
#endif

constexpr uint8_t OLED_SDA_PIN = 11;
constexpr uint8_t OLED_SCL_PIN = 12;
constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr uint8_t OLED_WIDTH = 128;
constexpr uint8_t OLED_HEIGHT = 64;

constexpr uint8_t TOUCH_PIN = 7;
// First-channel laboratory candidate inherited from the OpenSnare H1 engine.
// The OpenRide PCB and sensor installation have not been hardware-validated.
constexpr uint8_t PIEZO_P1_PIN = 4;
constexpr uint8_t TOUCH_ON_PERCENT = 12;
constexpr uint8_t TOUCH_OFF_PERCENT = 5;
constexpr uint32_t TOUCH_MIN_DELTA = 100;
constexpr uint16_t TOUCH_CALIBRATION_SAMPLES = 160;
constexpr uint32_t TOUCH_CALIBRATION_SETTLE_MS = 300;
constexpr uint32_t TOUCH_CALIBRATION_INTERVAL_MS = 3;

constexpr char AP_SSID[] = "OpenRide-Setup";
constexpr char AP_PASSWORD[] = "openride";
constexpr char MDNS_HOSTNAME[] = "openride";
constexpr char PREFERENCES_NAMESPACE[] = "openride";
constexpr char INSTRUMENT_NAMESPACE[] = "openride-midi";
constexpr char SSID_KEY[] = "wifi_ssid";
constexpr char PASSWORD_KEY[] = "wifi_pass";

constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 30000;
constexpr uint32_t RESTART_DELAY_MS = 1200;
constexpr uint32_t MIDI_NOTE_LENGTH_MS = 50;
constexpr uint16_t P1_HIT_THRESHOLD = 80;  // Bench starting point; tune with the assembled pad.
constexpr uint32_t P1_PEAK_SCAN_US = 35000;
constexpr uint32_t P1_RETRIGGER_GUARD_US = 80000;

enum class RideZone : uint8_t {
  Bell,
  Bow,
  Edge
};

struct InstrumentSettings {
  bool piezoSource = false;
  bool fixedVelocityEnabled = true;
  uint8_t fixedVelocity = 100;
  uint8_t bellNote = 53;
  uint8_t bowNote = 29;
  uint8_t edgeNote = 52;
  uint8_t muteNote = 54;
  uint8_t channel = 10;
};

struct LiveMidiState {
  uint8_t note = 29;
  uint8_t velocity = 100;
  const char* articulation = "Bow";
};

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);
USBMIDI midi("OpenRide");
WebServer server(80);
Preferences preferences;

bool displayAvailable = false;
bool midiAvailable = false;
bool stationConnected = false;
bool mdnsAvailable = false;
bool restartScheduled = false;
bool midiNoteActive = false;
bool touchDetected = false;
bool previousTouchDetected = false;
bool rideAwaitingChoke = false;

String savedSsid;
String savedPassword;
uint32_t lastWifiAttemptMs = 0;
uint32_t restartAtMs = 0;
uint32_t midiNoteOffAtMs = 0;
uint8_t activeMidiNote = 0;
uint8_t activeMidiChannel = 10;
InstrumentSettings instrumentSettings;
LiveMidiState liveMidi;

uint16_t p1Raw = 0;
uint16_t p1DisplayedPeak = 0;
uint16_t p1LastPeak = 0;
uint16_t p1ActivePeak = 0;
uint32_t p1HitCount = 0;
uint32_t p1HitStartedUs = 0;
uint32_t p1PeakUpdatedMs = 0;
bool p1HitInProgress = false;
bool p1Armed = true;

enum class TouchCalibrationPhase : uint8_t {
  Idle,
  Settling,
  Sampling
};

TouchCalibrationPhase touchCalibrationPhase = TouchCalibrationPhase::Idle;
uint32_t touchRaw = 0;
uint32_t touchBaseline = 0;
uint32_t touchOnThreshold = 0;
uint32_t touchOffThreshold = 0;
uint32_t touchCalibrationDueMs = 0;
uint64_t touchCalibrationTotal = 0;
uint16_t touchCalibrationSampleCount = 0;

bool deadlineReached(uint32_t deadline) {
  return static_cast<int32_t>(millis() - deadline) >= 0;
}

void drawCenteredText(const String& text, int16_t baselineY) {
  int16_t boundsX;
  int16_t boundsY;
  uint16_t boundsWidth;
  uint16_t boundsHeight;

  display.getTextBounds(text, 0, baselineY,
                        &boundsX, &boundsY, &boundsWidth, &boundsHeight);
  const int16_t cursorX =
      (OLED_WIDTH - static_cast<int16_t>(boundsWidth)) / 2 - boundsX;
  display.setCursor(cursorX, baselineY);
  display.print(text);
}

String fitStatusText(const String& text, size_t maximumCharacters) {
  if (text.length() <= maximumCharacters) {
    return text;
  }
  if (maximumCharacters <= 3) {
    return text.substring(0, maximumCharacters);
  }
  return text.substring(0, maximumCharacters - 3) + "...";
}

uint8_t networkSignalBars() {
  if (!stationConnected) {
    return 4;
  }

  const int32_t rssi = WiFi.RSSI();
  if (rssi >= -55) return 4;
  if (rssi >= -67) return 3;
  if (rssi >= -75) return 2;
  return 1;
}

void drawNetworkSignal(uint8_t activeBars) {
  constexpr int16_t firstX = 110;
  constexpr int16_t bottomY = 14;
  constexpr int16_t barWidth = 2;

  for (uint8_t index = 0; index < 4; ++index) {
    const int16_t height = 3 + index * 3;
    const int16_t x = firstX + index * 5;
    if (index < activeBars) {
      display.fillRect(x, bottomY - height + 1, barWidth, height,
                       SSD1306_WHITE);
    } else {
      display.drawRect(x, bottomY - height + 1, barWidth, height,
                       SSD1306_WHITE);
    }
  }
}

void showNetworkInfo(const String& networkLabel,
                     const String& networkName,
                     const IPAddress& ipAddress) {
  if (!displayAvailable) {
    return;
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setFont();
  display.setTextSize(1);
  display.setCursor(0, 4);
  display.print(fitStatusText(networkName, 17));
  drawNetworkSignal(networkSignalBars());

  drawCenteredText("OpenRide", 18);

  display.setFont(&FreeSans9pt7b);
  display.setTextSize(1);
  drawCenteredText(ipAddress.toString(), 43);

  display.setFont();
  display.setTextSize(1);
  if (networkLabel == "Setup") {
    drawCenteredText(String("Password: ") + AP_PASSWORD, 53);
  } else {
    drawCenteredText("openride.local", 53);
  }

  display.display();
}

String currentNetworkMode() {
  return stationConnected ? "Home Wi-Fi" : "Setup access point";
}

String currentNetworkName() {
  return stationConnected ? WiFi.SSID() : String(AP_SSID);
}

IPAddress currentIpAddress() {
  return stationConnected ? WiFi.localIP() : WiFi.softAPIP();
}

String jsonEscape(const String& value) {
  String escaped;
  escaped.reserve(value.length() + 8);

  for (size_t index = 0; index < value.length(); ++index) {
    const char character = value[index];
    switch (character) {
      case '"':
        escaped += F("\\\"");
        break;
      case '\\':
        escaped += F("\\\\");
        break;
      case '\b':
        escaped += F("\\b");
        break;
      case '\f':
        escaped += F("\\f");
        break;
      case '\n':
        escaped += F("\\n");
        break;
      case '\r':
        escaped += F("\\r");
        break;
      case '\t':
        escaped += F("\\t");
        break;
      default:
        if (static_cast<uint8_t>(character) < 0x20) {
          char unicodeEscape[7];
          snprintf(unicodeEscape, sizeof(unicodeEscape), "\\u%04x",
                   static_cast<uint8_t>(character));
          escaped += unicodeEscape;
        } else {
          escaped += character;
        }
    }
  }

  return escaped;
}

void scheduleRestart() {
  restartScheduled = true;
  restartAtMs = millis() + RESTART_DELAY_MS;
}

uint32_t touchPercentageDelta(uint32_t baseline, uint8_t percent) {
  const uint32_t calculated = (baseline * percent) / 100;
  return calculated > TOUCH_MIN_DELTA ? calculated : TOUCH_MIN_DELTA;
}

void updateTouchThresholds() {
  touchOnThreshold =
      touchBaseline + touchPercentageDelta(touchBaseline, TOUCH_ON_PERCENT);
  touchOffThreshold =
      touchBaseline + touchPercentageDelta(touchBaseline, TOUCH_OFF_PERCENT);
}

bool touchCalibrationActive() {
  return touchCalibrationPhase != TouchCalibrationPhase::Idle;
}

void startTouchCalibration() {
  touchDetected = false;
  touchCalibrationTotal = 0;
  touchCalibrationSampleCount = 0;
  touchCalibrationPhase = TouchCalibrationPhase::Settling;
  touchCalibrationDueMs = millis() + TOUCH_CALIBRATION_SETTLE_MS;
  Serial.println("Leave the capacitive electrode untouched: calibrating...");
}

void finishTouchCalibration() {
  touchBaseline = touchCalibrationTotal / TOUCH_CALIBRATION_SAMPLES;
  touchRaw = touchBaseline;
  updateTouchThresholds();
  touchCalibrationPhase = TouchCalibrationPhase::Idle;
  Serial.printf("Touch calibrated: baseline=%lu, on=%lu, off=%lu\n",
                static_cast<unsigned long>(touchBaseline),
                static_cast<unsigned long>(touchOnThreshold),
                static_cast<unsigned long>(touchOffThreshold));
}

void updateTouchSensor() {
  if (touchCalibrationPhase == TouchCalibrationPhase::Settling) {
    if (deadlineReached(touchCalibrationDueMs)) {
      touchCalibrationPhase = TouchCalibrationPhase::Sampling;
      touchCalibrationDueMs = millis();
    }
    return;
  }

  if (touchCalibrationPhase == TouchCalibrationPhase::Sampling) {
    if (!deadlineReached(touchCalibrationDueMs)) {
      return;
    }

    touchRaw = touchRead(TOUCH_PIN);
    touchCalibrationTotal += touchRaw;
    ++touchCalibrationSampleCount;
    touchCalibrationDueMs = millis() + TOUCH_CALIBRATION_INTERVAL_MS;

    if (touchCalibrationSampleCount >= TOUCH_CALIBRATION_SAMPLES) {
      finishTouchCalibration();
    }
    return;
  }

  touchRaw = touchRead(TOUCH_PIN);
  if (!touchDetected) {
    if (touchRaw >= touchOnThreshold) {
      touchDetected = true;
    } else {
      touchBaseline = ((touchBaseline * 255UL) + touchRaw) / 256UL;
      updateTouchThresholds();
    }
  } else if (touchRaw <= touchOffThreshold) {
    touchDetected = false;
  }
}

void sendNoStorePage(const char* page) {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html; charset=utf-8", page);
}

void handleHomePage() {
  sendNoStorePage(HOME_PAGE_HTML);
}

void handleConfigurationPage() {
  sendNoStorePage(CONFIGURATION_PAGE_HTML);
}

void handlePing() {
  server.send(200, "text/plain; charset=utf-8",
              "Communication with OpenRide confirmed.");
}

void handleTouchStatus() {
  const uint32_t touchDelta =
      touchRaw > touchBaseline ? touchRaw - touchBaseline : 0;
  char json[256];
  snprintf(json, sizeof(json),
           "{\"raw\":%lu,\"baseline\":%lu,\"delta\":%lu,"
           "\"onThreshold\":%lu,\"offThreshold\":%lu,"
           "\"touched\":%s,\"calibrating\":%s}",
           static_cast<unsigned long>(touchRaw),
           static_cast<unsigned long>(touchBaseline),
           static_cast<unsigned long>(touchDelta),
           static_cast<unsigned long>(touchOnThreshold),
           static_cast<unsigned long>(touchOffThreshold),
           touchDetected ? "true" : "false",
           touchCalibrationActive() ? "true" : "false");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void handleSystemStatus() {
  const String networkMode = jsonEscape(currentNetworkMode());
  const String networkName = jsonEscape(currentNetworkName());
  const String ipAddress = currentIpAddress().toString();
  const String configuredSsid = jsonEscape(savedSsid);
  const char* localName =
      stationConnected ? "openride.local" : "Available after home Wi-Fi connects";
  const char* usbMidiStatus = !midiAvailable
                                  ? "Not started"
                                  : (static_cast<bool>(USB)
                                         ? "Connected to host as OpenRide"
                                         : "Started; waiting for USB host");

  String json;
  json.reserve(512);
  json += F("{\"networkMode\":\"");
  json += networkMode;
  json += F("\",\"networkName\":\"");
  json += networkName;
  json += F("\",\"ipAddress\":\"");
  json += ipAddress;
  json += F("\",\"localName\":\"");
  json += localName;
  json += F("\",\"usbMidi\":\"");
  json += usbMidiStatus;
  json += F("\",\"configuredSsid\":\"");
  json += configuredSsid;
  json += F("\",\"flashMB\":");
  json += ESP.getFlashChipSize() / (1024 * 1024);
  json += F(",\"psramMB\":");
  json += ESP.getPsramSize() / (1024 * 1024);
  json += F(",\"freeHeapKB\":");
  json += ESP.getFreeHeap() / 1024;
  json += F(",\"freePsramKB\":");
  json += ESP.getFreePsram() / 1024;
  json += '}';

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void handleTouchCalibration() {
  if (touchCalibrationActive()) {
    server.send(409, "text/plain; charset=utf-8",
                "Touch calibration is already running.");
    return;
  }

  startTouchCalibration();
  server.send(202, "text/plain; charset=utf-8",
              "Touch calibration started.");
}

void handleSaveWifi() {
  if (!server.hasArg("ssid") || !server.hasArg("password")) {
    server.send(400, "text/plain; charset=utf-8",
                "SSID and password fields are required.");
    return;
  }

  String newSsid = server.arg("ssid");
  const String submittedPassword = server.arg("password");
  const bool openNetwork = server.hasArg("open_network");
  String passwordToSave = submittedPassword;

  if (newSsid.isEmpty() || newSsid.length() > 32) {
    server.send(400, "text/plain; charset=utf-8",
                "SSID must contain between 1 and 32 bytes.");
    return;
  }
  if (openNetwork && !submittedPassword.isEmpty()) {
    server.send(400, "text/plain; charset=utf-8",
                "Clear the password field when selecting an open network.");
    return;
  }
  if (!openNetwork && submittedPassword.isEmpty() &&
      newSsid == savedSsid && !savedPassword.isEmpty()) {
    passwordToSave = savedPassword;
  } else if (!openNetwork &&
             (submittedPassword.length() < 8 || submittedPassword.length() > 63)) {
    server.send(400, "text/plain; charset=utf-8",
                "Password must contain 8 to 63 characters, or explicitly select an open network.");
    return;
  }

  if (!preferences.begin(PREFERENCES_NAMESPACE, false)) {
    server.send(500, "text/plain; charset=utf-8",
                "Could not open non-volatile storage.");
    return;
  }

  const size_t ssidBytes = preferences.putString(SSID_KEY, newSsid);
  const size_t passwordBytes = preferences.putString(PASSWORD_KEY, passwordToSave);
  preferences.end();

  if (ssidBytes == 0 || (!passwordToSave.isEmpty() && passwordBytes == 0)) {
    server.send(500, "text/plain; charset=utf-8",
                "Could not save the Wi-Fi configuration.");
    return;
  }

  server.send(200, "text/plain; charset=utf-8",
              "Wi-Fi saved. OpenRide is restarting; reconnect to OpenRide-Setup if the home network cannot be reached.");
  scheduleRestart();
}

void handleForgetWifi() {
  if (!preferences.begin(PREFERENCES_NAMESPACE, false)) {
    server.send(500, "text/plain; charset=utf-8",
                "Could not open non-volatile storage.");
    return;
  }
  const bool cleared = preferences.clear();
  preferences.end();

  if (!cleared) {
    server.send(500, "text/plain; charset=utf-8",
                "Could not remove the Wi-Fi configuration.");
    return;
  }

  server.send(200, "text/plain; charset=utf-8",
              "Saved Wi-Fi removed. OpenRide is restarting in setup mode.");
  scheduleRestart();
}

bool readNumericArgument(const char* name,
                         long minimum,
                         long maximum,
                         uint8_t& result) {
  if (!server.hasArg(name)) {
    return false;
  }

  const String value = server.arg(name);
  if (value.isEmpty()) {
    return false;
  }

  char* end = nullptr;
  const long parsed = strtol(value.c_str(), &end, 10);
  if (*end != '\0' || parsed < minimum || parsed > maximum) {
    return false;
  }

  result = static_cast<uint8_t>(parsed);
  return true;
}

bool usbMidiReady() {
  return midiAvailable && static_cast<bool>(USB);
}

bool requireUsbMidiHost() {
  if (usbMidiReady()) {
    return true;
  }

  server.send(503, "text/plain; charset=utf-8",
              "USB MIDI is not connected to a host.");
  return false;
}

bool requireCompletedTouchCalibration() {
  if (!touchCalibrationActive()) {
    return true;
  }

  server.send(409, "text/plain; charset=utf-8",
              "Wait for capacitive sensor calibration to finish.");
  return false;
}

void sendMidiNote(uint8_t note, uint8_t velocity, uint8_t channel) {
  if (midiNoteActive) {
    midi.noteOff(activeMidiNote, 0, activeMidiChannel);
  }

  activeMidiNote = note;
  activeMidiChannel = channel;
  midi.noteOn(note, velocity, channel);
  midiNoteActive = true;
  midiNoteOffAtMs = millis() + MIDI_NOTE_LENGTH_MS;
}

void loadInstrumentSettings() {
  if (!preferences.begin(INSTRUMENT_NAMESPACE, true)) return;
  instrumentSettings.piezoSource = preferences.getBool("piezo", false);
  instrumentSettings.fixedVelocityEnabled = preferences.getBool("fixed", true);
  instrumentSettings.fixedVelocity = preferences.getUChar("velocity", 100);
  instrumentSettings.bellNote = preferences.getUChar("bell", 53);
  instrumentSettings.bowNote = preferences.getUChar("bow", 29);
  instrumentSettings.edgeNote = preferences.getUChar("edge", 52);
  instrumentSettings.muteNote = preferences.getUChar("mute", 54);
  instrumentSettings.channel = preferences.getUChar("channel", 10);
  preferences.end();
}

void saveInstrumentSettings() {
  if (!preferences.begin(INSTRUMENT_NAMESPACE, false)) return;
  preferences.putBool("piezo", instrumentSettings.piezoSource);
  preferences.putBool("fixed", instrumentSettings.fixedVelocityEnabled);
  preferences.putUChar("velocity", instrumentSettings.fixedVelocity);
  preferences.putUChar("bell", instrumentSettings.bellNote);
  preferences.putUChar("bow", instrumentSettings.bowNote);
  preferences.putUChar("edge", instrumentSettings.edgeNote);
  preferences.putUChar("mute", instrumentSettings.muteNote);
  preferences.putUChar("channel", instrumentSettings.channel);
  preferences.end();
}

uint8_t velocityFromPeak(uint16_t peak) {
  if (peak <= P1_HIT_THRESHOLD) return 1;
  const uint32_t scaled = 1UL +
      (static_cast<uint32_t>(peak - P1_HIT_THRESHOLD) * 126UL) /
      (4095UL - P1_HIT_THRESHOLD);
  return static_cast<uint8_t>(scaled > 127 ? 127 : scaled);
}

void emitRideHit(RideZone zone, uint8_t velocity) {
  liveMidi.velocity = velocity;

  if (touchDetected) {
    liveMidi.note = instrumentSettings.muteNote;
    liveMidi.articulation = "Muted Hit";
    rideAwaitingChoke = false;
  } else {
    switch (zone) {
      case RideZone::Bell:
        liveMidi.note = instrumentSettings.bellNote;
        liveMidi.articulation = "Bell";
        break;
      case RideZone::Edge:
        liveMidi.note = instrumentSettings.edgeNote;
        liveMidi.articulation = "Edge";
        break;
      case RideZone::Bow:
      default:
        liveMidi.note = instrumentSettings.bowNote;
        liveMidi.articulation = "Bow Tip";
        break;
    }
    rideAwaitingChoke = true;
  }

  sendMidiNote(liveMidi.note, velocity, instrumentSettings.channel);
}

void updateRideChoke() {
  if (touchCalibrationActive()) {
    previousTouchDetected = touchDetected;
    return;
  }

  const bool touchStarted = touchDetected && !previousTouchDetected;
  previousTouchDetected = touchDetected;
  if (!touchStarted || !rideAwaitingChoke || !usbMidiReady()) return;

  liveMidi.note = instrumentSettings.muteNote;
  liveMidi.velocity = instrumentSettings.fixedVelocity;
  liveMidi.articulation = "Choke";
  sendMidiNote(liveMidi.note, liveMidi.velocity, instrumentSettings.channel);
  rideAwaitingChoke = false;
}

void sampleP1Piezo() {
  const uint32_t nowUs = micros();
  const uint32_t nowMs = millis();
  p1Raw = analogRead(PIEZO_P1_PIN);

  if (p1Raw > p1DisplayedPeak) {
    p1DisplayedPeak = p1Raw;
    p1PeakUpdatedMs = nowMs;
  }
  if (p1Armed && !p1HitInProgress && p1Raw >= P1_HIT_THRESHOLD &&
      nowUs - p1HitStartedUs >= P1_PEAK_SCAN_US) {
    p1HitInProgress = true;
    p1HitStartedUs = nowUs;
    p1ActivePeak = p1Raw;
    p1Armed = false;
  }
  if (p1HitInProgress) {
    if (p1Raw > p1ActivePeak) p1ActivePeak = p1Raw;
    if (nowUs - p1HitStartedUs >= P1_PEAK_SCAN_US) {
      p1LastPeak = p1ActivePeak;
      p1ActivePeak = 0;
      p1HitInProgress = false;
      ++p1HitCount;
      if (instrumentSettings.piezoSource && usbMidiReady() &&
          !touchCalibrationActive()) {
        const uint8_t velocity = instrumentSettings.fixedVelocityEnabled
                                     ? instrumentSettings.fixedVelocity
                                     : velocityFromPeak(p1LastPeak);
        // One piezo cannot classify ride zones; P1 is represented as Bow Tip.
        emitRideHit(RideZone::Bow, velocity);
      }
    }
  }
  if (!p1HitInProgress && nowUs - p1HitStartedUs >= P1_RETRIGGER_GUARD_US &&
      p1Raw < P1_HIT_THRESHOLD / 4) p1Armed = true;
  if (p1DisplayedPeak && nowMs - p1PeakUpdatedMs >= 1500) p1DisplayedPeak = 0;
}

void handleHomeStatus() {
  char json[512];
  snprintf(json, sizeof(json),
    "{\"source\":\"%s\",\"fixed\":%s,\"fixedVelocity\":%u,"
    "\"bellNote\":%u,\"bowNote\":%u,\"edgeNote\":%u,\"muteNote\":%u,"
    "\"channel\":%u,\"touch\":%s,\"calibrating\":%s,"
    "\"midiReady\":%s,\"chokePending\":%s,\"note\":%u,\"velocity\":%u,"
    "\"articulation\":\"%s\",\"p1Raw\":%u,"
    "\"p1Peak\":%u,\"p1LastPeak\":%u,\"p1Hits\":%lu,\"p1Threshold\":%u}",
    instrumentSettings.piezoSource ? "piezo" : "screen",
    instrumentSettings.fixedVelocityEnabled ? "true" : "false",
    instrumentSettings.fixedVelocity, instrumentSettings.bellNote,
    instrumentSettings.bowNote, instrumentSettings.edgeNote,
    instrumentSettings.muteNote,
    instrumentSettings.channel, touchDetected ? "true" : "false",
    touchCalibrationActive() ? "true" : "false", usbMidiReady() ? "true" : "false",
    rideAwaitingChoke ? "true" : "false", liveMidi.note, liveMidi.velocity,
    liveMidi.articulation,
    p1Raw, p1DisplayedPeak, p1LastPeak,
    static_cast<unsigned long>(p1HitCount), P1_HIT_THRESHOLD);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void handleInstrumentSettings() {
  if (!server.hasArg("source") || !server.hasArg("fixed") ||
      !readNumericArgument("velocity", 1, 127, instrumentSettings.fixedVelocity) ||
      !readNumericArgument("bell", 0, 127, instrumentSettings.bellNote) ||
      !readNumericArgument("bow", 0, 127, instrumentSettings.bowNote) ||
      !readNumericArgument("edge", 0, 127, instrumentSettings.edgeNote) ||
      !readNumericArgument("mute", 0, 127, instrumentSettings.muteNote)) {
    server.send(400, "text/plain; charset=utf-8", "Invalid instrument settings.");
    return;
  }
  const String source = server.arg("source");
  if (source != "screen" && source != "piezo") {
    server.send(400, "text/plain; charset=utf-8", "Source must be screen or piezo.");
    return;
  }
  instrumentSettings.piezoSource = source == "piezo";
  instrumentSettings.fixedVelocityEnabled = server.arg("fixed") == "1";
  if (!instrumentSettings.piezoSource) instrumentSettings.fixedVelocityEnabled = true;
  saveInstrumentSettings();
  server.send(204);
}

void handleScreenHit() {
  if (instrumentSettings.piezoSource) {
    server.send(409, "text/plain; charset=utf-8", "Select Screen input first.");
    return;
  }
  if (!server.hasArg("zone")) {
    server.send(400, "text/plain; charset=utf-8", "Zone is required.");
    return;
  }
  const String zone = server.arg("zone");
  RideZone rideZone;
  if (zone == "bell") rideZone = RideZone::Bell;
  else if (zone == "bow") rideZone = RideZone::Bow;
  else if (zone == "edge") rideZone = RideZone::Edge;
  else {
    server.send(400, "text/plain; charset=utf-8", "Zone must be bell, bow, or edge.");
    return;
  }
  if (!requireUsbMidiHost() || !requireCompletedTouchCalibration()) return;
  emitRideHit(rideZone, instrumentSettings.fixedVelocity);
  handleHomeStatus();
}

void handleMidiTest() {
  uint8_t note;
  uint8_t velocity;
  uint8_t channel;

  if (!readNumericArgument("note", 0, 127, note) ||
      !readNumericArgument("velocity", 1, 127, velocity) ||
      !readNumericArgument("channel", 1, 16, channel)) {
    server.send(400, "text/plain; charset=utf-8",
                "Use note 0-127, velocity 1-127, and channel 1-16.");
    return;
  }

  if (!requireUsbMidiHost()) {
    return;
  }

  sendMidiNote(note, velocity, channel);

  server.send(200, "text/plain; charset=utf-8",
              "MIDI note sent to the USB host.");
}

void handleNotFound() {
  server.send(404, "text/plain; charset=utf-8", "Page not found.");
}

void loadWifiConfiguration() {
  if (!preferences.begin(PREFERENCES_NAMESPACE, true)) {
    Serial.println("Could not read Wi-Fi configuration.");
    return;
  }
  savedSsid = preferences.getString(SSID_KEY, "");
  savedPassword = preferences.getString(PASSWORD_KEY, "");
  preferences.end();
}

void startStationConnection() {
  if (savedSsid.isEmpty()) {
    return;
  }

  WiFi.begin(savedSsid.c_str(), savedPassword.c_str());
  lastWifiAttemptMs = millis();
  Serial.printf("Connecting to saved Wi-Fi: %s\n", savedSsid.c_str());
}

void startMdns() {
  if (mdnsAvailable) {
    MDNS.end();
    mdnsAvailable = false;
  }

  mdnsAvailable = MDNS.begin(MDNS_HOSTNAME);
  if (mdnsAvailable) {
    MDNS.addService("http", "tcp", 80);
    Serial.println("mDNS available at http://openride.local");
  } else {
    Serial.println("Could not start mDNS.");
  }
}

void updateNetworkState() {
  const bool connectedNow = WiFi.status() == WL_CONNECTED;

  if (connectedNow && !stationConnected) {
    stationConnected = true;
    startMdns();
    showNetworkInfo("WiFi", WiFi.SSID(), WiFi.localIP());
    Serial.printf("Home Wi-Fi connected: %s\n", WiFi.SSID().c_str());
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    return;
  }

  if (!connectedNow && stationConnected) {
    stationConnected = false;
    if (mdnsAvailable) {
      MDNS.end();
      mdnsAvailable = false;
    }
    showNetworkInfo("Setup", AP_SSID, WiFi.softAPIP());
    Serial.println("Home Wi-Fi disconnected; setup access point remains available.");
  }

  if (!connectedNow && !savedSsid.isEmpty() &&
      millis() - lastWifiAttemptMs >= WIFI_RETRY_INTERVAL_MS) {
    WiFi.disconnect(false, false);
    startStationConnection();
  }
}

void updateMidiNote() {
  if (midiNoteActive && deadlineReached(midiNoteOffAtMs)) {
    midi.noteOff(activeMidiNote, 0, activeMidiChannel);
    midiNoteActive = false;
  }
}

void printSystemInfo() {
  esp_chip_info_t chipInfo;
  esp_chip_info(&chipInfo);

  Serial.println();
  Serial.println("================================");
  Serial.println("       OpenRide ESP32-S3       ");
  Serial.println("================================");
  Serial.printf("Cores: %d\n", chipInfo.cores);
  Serial.printf("Chip revision: %d\n", chipInfo.revision);
  Serial.printf("Detected flash: %lu MB\n",
                static_cast<unsigned long>(ESP.getFlashChipSize() / (1024 * 1024)));
  Serial.printf("Detected PSRAM: %lu MB\n",
                static_cast<unsigned long>(ESP.getPsramSize() / (1024 * 1024)));
  Serial.printf("Free heap: %lu KB\n",
                static_cast<unsigned long>(ESP.getFreeHeap() / 1024));
  Serial.printf("Free PSRAM: %lu KB\n",
                static_cast<unsigned long>(ESP.getFreePsram() / 1024));
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  printSystemInfo();

  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  displayAvailable = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  if (!displayAvailable) {
    Serial.println("OLED not detected; continuing without the display.");
  }

  startTouchCalibration();

  analogReadResolution(12);
  analogSetPinAttenuation(PIEZO_P1_PIN, ADC_11db);
  pinMode(PIEZO_P1_PIN, INPUT);

  USB.manufacturerName("OpenRide Project");
  USB.productName("OpenRide");
  midi.begin();
  midiAvailable = USB.begin();
  Serial.println(midiAvailable ? "USB MIDI started." : "Could not start USB MIDI.");

  loadWifiConfiguration();
  loadInstrumentSettings();
  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(true);

  if (!WiFi.softAP(AP_SSID, AP_PASSWORD)) {
    Serial.println("Could not start the setup access point.");
    while (true) {
      delay(1000);
    }
  }

  Serial.printf("Setup network: %s\n", AP_SSID);
  Serial.print("Setup IP address: ");
  Serial.println(WiFi.softAPIP());
  showNetworkInfo("Setup", AP_SSID, WiFi.softAPIP());
  startStationConnection();

  server.on("/", HTTP_GET, handleHomePage);
  server.on("/config", HTTP_GET, handleConfigurationPage);
  server.on("/ping", HTTP_GET, handlePing);
  server.on("/wifi", HTTP_POST, handleSaveWifi);
  server.on("/wifi/forget", HTTP_POST, handleForgetWifi);
  server.on("/midi/test", HTTP_POST, handleMidiTest);
  server.on("/api/status", HTTP_GET, handleSystemStatus);
  server.on("/api/home", HTTP_GET, handleHomeStatus);
  server.on("/api/instrument", HTTP_POST, handleInstrumentSettings);
  server.on("/midi/screen-hit", HTTP_POST, handleScreenHit);
  server.on("/api/touch", HTTP_GET, handleTouchStatus);
  server.on("/api/touch/calibrate", HTTP_POST, handleTouchCalibration);
  server.onNotFound(handleNotFound);
  server.begin();

  Serial.println("Web server started.");
  Serial.println("Instrument page: http://192.168.4.1/");
  Serial.println("Configuration page: http://192.168.4.1/config");
  Serial.printf("Capacitive choke electrode candidate: GPIO %u (T7)\n", TOUCH_PIN);
  Serial.printf("P1 ride piezo candidate: GPIO %u\n", PIEZO_P1_PIN);
}

void loop() {
  sampleP1Piezo();
  server.handleClient();
  updateTouchSensor();
  updateRideChoke();
  updateNetworkState();
  updateMidiNote();

  if (restartScheduled && deadlineReached(restartAtMs)) {
    ESP.restart();
  }

  delay(2);
}
