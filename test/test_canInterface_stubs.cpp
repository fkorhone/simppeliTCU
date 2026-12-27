#include <stdint.h>
#include <stddef.h>
#include <vector>

#include "../simppeliTCU/vehicleTypes.h"

struct SentCANMessage {
    uint32_t id;
    uint8_t len;
    uint8_t data[8];
};

std::vector<SentCANMessage> sentCANMessages;

bool carIsAwake = false;
int nagScreenPopupCount = 0;
int aze0NagScreenPopupCount = 0;
int gpsDataUpdateCount = 0;
LeafGpsData lastGpsData_value = {};

float lastSOC_value = -1.0f;
float lastTemp_value = -100.0f;
bool lastCharging_value = false;
ChargerState lastChargerState_value = ChargerState::IDLE;
bool lastHVAC_value = false;
bool lastDoor_fl = false;
bool lastDoor_fr = false;
bool lastDoor_rl = false;
bool lastDoor_rr = false;
bool lastDoor_trunk = false;
bool lastLockStatus = false;
float lastHVACSetpoint_value = 0.0f;
float lastFanSpeed_value = 0.0f;
bool lastHeating_value = false;
bool lastCooling_value = false;
VentilationMode lastVentilationMode_value = VentilationMode::UNKNOWN;
uint32_t lastOdometer_value = 0;

void handleOdometer(uint32_t km) {
    lastOdometer_value = km;
}

void handleRawSOC(float soc) {
    lastSOC_value = soc;
}

void handleCabinTemp(float temp) {
    lastTemp_value = temp;
}

void handleCarAwake() {
    carIsAwake = true;
}

void handleChargerStatus(bool isCharging, ChargerState state) {
    lastCharging_value = isCharging;
    lastChargerState_value = state;
}

void handleHVACStatus(bool isOn) {
    lastHVAC_value = isOn;
}

void handleDoorStatus(bool fl, bool fr, bool rl, bool rr, bool trunk) {
    lastDoor_fl = fl;
    lastDoor_fr = fr;
    lastDoor_rl = rl;
    lastDoor_rr = rr;
    lastDoor_trunk = trunk;
}

void handleLockStatus(bool locked) {
    lastLockStatus = locked;
}

void handleHVACSetpoint(float setpoint) {
    lastHVACSetpoint_value = setpoint;
}

void handleFanSpeed(float speed) {
    lastFanSpeed_value = speed;
}

void handleHeatingMode(bool heating, bool cooling) {
    lastHeating_value = heating;
    lastCooling_value = cooling;
}

void handleVentilationMode(VentilationMode mode) {
    lastVentilationMode_value = mode;
}

void handleNagScreenPopup() {
    nagScreenPopupCount++;
}

void handleAze0NagScreenPopup() {
    aze0NagScreenPopupCount++;
}

void handleGPSData(const LeafGpsData& gps) {
    lastGpsData_value = gps;
    gpsDataUpdateCount++;
}

void sendCAN(uint32_t id, const uint8_t* data, uint8_t len) {
    SentCANMessage msg{};
    msg.id = id;
    msg.len = len > 8 ? 8 : len;
    for (uint8_t i = 0; i < msg.len; i++) {
        msg.data[i] = data[i];
    }
    sentCANMessages.push_back(msg);
}

void resetCanLogTimestamps() {
}
