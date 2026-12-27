#include <gtest/gtest.h>
#include <cstring>
#include <vector>
#include "../simppeliTCU/canLeafZE1.h"
#include "../simppeliTCU/vehicleTypes.h"

struct SentCANMessage {
    uint32_t id;
    uint8_t len;
    uint8_t data[8];
};

// Mock callback functions to capture parsed values - these are defined in test_canInterface_stubs.cpp
extern std::vector<SentCANMessage> sentCANMessages;
extern bool carIsAwake;
extern int nagScreenPopupCount;
extern int aze0NagScreenPopupCount;
extern int gpsDataUpdateCount;
extern LeafGpsData lastGpsData_value;
extern float lastSOC_value;
extern float lastTemp_value;
extern bool lastCharging_value;
extern ChargerState lastChargerState_value;
extern bool lastHVAC_value;
extern bool lastDoor_fl;
extern bool lastDoor_fr;
extern bool lastDoor_rl;
extern bool lastDoor_rr;
extern bool lastDoor_trunk;
extern bool lastLockStatus;
extern float lastHVACSetpoint_value;
extern float lastFanSpeed_value;
extern bool lastHeating_value;
extern bool lastCooling_value;
extern uint32_t lastOdometer_value;

// Accessor functions for the test
namespace {
    void resetMocks() {
        lastSOC_value = -1.0f;
        lastTemp_value = -100.0f;
        carIsAwake = false;
        lastCharging_value = false;
        lastChargerState_value = ChargerState::IDLE;
        lastHVAC_value = false;
        lastDoor_fl = false;
        lastDoor_fr = false;
        lastDoor_rl = false;
        lastDoor_rr = false;
        lastDoor_trunk = false;
        lastLockStatus = false;
        lastHVACSetpoint_value = 0.0f;
        lastFanSpeed_value = 0.0f;
        lastHeating_value = false;
        lastCooling_value = false;
        lastOdometer_value = 0;
        nagScreenPopupCount = 0;
        aze0NagScreenPopupCount = 0;
        gpsDataUpdateCount = 0;
        lastGpsData_value = {};
        sentCANMessages.clear();
    }
}

// Test SOC parsing
TEST(CanLeafZE1Parsing, SOC_Parsing) {
    resetMocks();
    
    uint8_t socData[] = {0x21, 0x98};
    handleReceivedMessage(0x55B, socData, sizeof(socData));
    EXPECT_NEAR(lastSOC_value, 13.4f, 0.01f);
    
    resetMocks();
    uint8_t socData2[] = {0x14, 0x00};
    handleReceivedMessage(0x55B, socData2, sizeof(socData2));
    EXPECT_NEAR(lastSOC_value, 8.0f, 0.01f);
    
    resetMocks();
    uint8_t socData3[] = {0x27, 0x00};
    handleReceivedMessage(0x55B, socData3, sizeof(socData3));
    EXPECT_NEAR(lastSOC_value, 15.6f, 0.01f);
}

// Test cabin temperature parsing
TEST(CanLeafZE1Parsing, CabinTemp_Parsing) {
    resetMocks();
    
    uint8_t tempData1[] = {0x78};
    handleReceivedMessage(0x54F, tempData1, sizeof(tempData1));
    EXPECT_NEAR(lastTemp_value, 20.0f, 0.01f);
    
    resetMocks();
    uint8_t tempData2[] = {0x50};
    handleReceivedMessage(0x54F, tempData2, sizeof(tempData2));
    EXPECT_NEAR(lastTemp_value, 0.0f, 0.01f);
    
    resetMocks();
    uint8_t tempData3[] = {0x3C};
    handleReceivedMessage(0x54F, tempData3, sizeof(tempData3));
    EXPECT_NEAR(lastTemp_value, -10.0f, 0.01f);
    
    resetMocks();
    uint8_t tempData4[] = {0xA0};
    handleReceivedMessage(0x54F, tempData4, sizeof(tempData4));
    EXPECT_NEAR(lastTemp_value, 40.0f, 0.01f);
}

// Test car awake parsing
TEST(CanLeafZE1Parsing, CarAwake_Parsing) {
    resetMocks();
    EXPECT_FALSE(carIsAwake);
    
    handleReceivedMessage(0x601, nullptr, 0);
    EXPECT_TRUE(carIsAwake);
}

// Test charger status parsing
TEST(CanLeafZE1Parsing, ChargerStatus_Parsing) {
    resetMocks();
    uint8_t chargeData1[] = {0x00, 0x00, 0x00, 0x00, 0x40, 0x02};
    handleReceivedMessage(0x390, chargeData1, sizeof(chargeData1));
    EXPECT_TRUE(lastCharging_value);
    EXPECT_EQ(lastChargerState_value, ChargerState::CHARGING);
    
    resetMocks();
    uint8_t chargeData2[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x02};
    handleReceivedMessage(0x390, chargeData2, sizeof(chargeData2));
    EXPECT_FALSE(lastCharging_value);
    EXPECT_EQ(lastChargerState_value, ChargerState::IDLE);
    
    resetMocks();
    uint8_t chargeData3[] = {0x00, 0x00, 0x00, 0x08, 0x00, 0x08};
    handleReceivedMessage(0x390, chargeData3, sizeof(chargeData3));
    EXPECT_TRUE(lastCharging_value);
    EXPECT_EQ(lastChargerState_value, ChargerState::CHARGING);
    
    resetMocks();
    uint8_t chargeData4[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x08};
    handleReceivedMessage(0x390, chargeData4, sizeof(chargeData4));
    EXPECT_FALSE(lastCharging_value);
    EXPECT_EQ(lastChargerState_value, ChargerState::INTERRUPTED);
    
    resetMocks();
    uint8_t chargeData5[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x04};
    handleReceivedMessage(0x390, chargeData5, sizeof(chargeData5));
    EXPECT_FALSE(lastCharging_value);
    EXPECT_EQ(lastChargerState_value, ChargerState::FINISHED);
    
    resetMocks();
    uint8_t chargeData6[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x18};
    handleReceivedMessage(0x390, chargeData6, sizeof(chargeData6));
    EXPECT_FALSE(lastCharging_value);
    EXPECT_EQ(lastChargerState_value, ChargerState::WAITING);
}

// Test HVAC status parsing
TEST(CanLeafZE1Parsing, HVACStatus_Parsing) {
    resetMocks();
    uint8_t hvacData1[] = {0x00, 0x01};
    handleReceivedMessage(0x54B, hvacData1, sizeof(hvacData1));
    EXPECT_TRUE(lastHVAC_value);
    
    resetMocks();
    uint8_t hvacData2[] = {0x00, 0x30};
    handleReceivedMessage(0x54B, hvacData2, sizeof(hvacData2));
    EXPECT_TRUE(lastHVAC_value);
    
    resetMocks();
    uint8_t hvacData3[] = {0x00, 0x08};
    handleReceivedMessage(0x54B, hvacData3, sizeof(hvacData3));
    EXPECT_FALSE(lastHVAC_value);
    
    resetMocks();
    uint8_t hvacData4[] = {0x00, 0x31};
    handleReceivedMessage(0x54B, hvacData4, sizeof(hvacData4));
    EXPECT_TRUE(lastHVAC_value);
}

// Test HVAC Setpoint parsing
TEST(CanLeafZE1Parsing, HVACSetpoint_Parsing) {
    resetMocks();
    
    // Setpoint is byte 4, divided by 2
    uint8_t hvacData1[] = {0x00, 0x00, 0x00, 0x00, 40, 0x00, 0x00, 0x00}; // 20.0 C
    handleReceivedMessage(0x54A, hvacData1, sizeof(hvacData1));
    EXPECT_NEAR(lastHVACSetpoint_value, 20.0f, 0.01f);
    
    resetMocks();
    uint8_t hvacData2[] = {0x00, 0x00, 0x00, 0x00, 33, 0x00, 0x00, 0x00}; // 16.5 C
    handleReceivedMessage(0x54A, hvacData2, sizeof(hvacData2));
    EXPECT_NEAR(lastHVACSetpoint_value, 16.5f, 0.01f);
}

// Test HVAC Fan Speed and Heating/Cooling Mode parsing
TEST(CanLeafZE1Parsing, HVACAdvancedMetrics_Parsing) {
    resetMocks();
    
    // Heating ON (bit 0), Fan Speed 7 (bits 5:3 = 111 -> 0x38)
    uint8_t hvacData1[] = {0x00, 0x01, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00};
    handleReceivedMessage(0x54B, hvacData1, sizeof(hvacData1));
    EXPECT_TRUE(lastHeating_value);
    EXPECT_FALSE(lastCooling_value);
    EXPECT_NEAR(lastFanSpeed_value, 100.0f, 0.01f);
    
    resetMocks();
    // Cooling ON (bit 4 -> 0x10), Heating OFF, Fan Speed 3 (bits 5:3 = 011 -> 0x18)
    uint8_t hvacData2[] = {0x00, 0x10, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00};
    handleReceivedMessage(0x54B, hvacData2, sizeof(hvacData2));
    EXPECT_FALSE(lastHeating_value);
    EXPECT_TRUE(lastCooling_value);
    EXPECT_NEAR(lastFanSpeed_value, 42.857f, 0.01f);
    
    resetMocks();
    // Heating ON and Cooling ON (0x11), Fan Speed 0 (0x00)
    uint8_t hvacData3[] = {0x00, 0x11, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    handleReceivedMessage(0x54B, hvacData3, sizeof(hvacData3));
    EXPECT_TRUE(lastHeating_value);
    EXPECT_TRUE(lastCooling_value);
    EXPECT_NEAR(lastFanSpeed_value, 0.0f, 0.01f);
}

// Test Doors and Locks parsing
TEST(CanLeafZE1Parsing, DoorsAndLocks_Parsing) {
    resetMocks();
    
    // Everything closed and unlocked
    uint8_t closedUnlockedData[] = {0x00, 0x00, 0x00};
    handleReceivedMessage(0x60D, closedUnlockedData, sizeof(closedUnlockedData));
    EXPECT_FALSE(lastDoor_trunk);
    EXPECT_FALSE(lastDoor_rr);
    EXPECT_FALSE(lastDoor_rl);
    EXPECT_FALSE(lastDoor_fr);
    EXPECT_FALSE(lastDoor_fl);
    EXPECT_FALSE(lastLockStatus);
    
    resetMocks();

    // All doors open and locked
    // Trunk=1(0x80), RL=1(0x40), RR=1(0x20), FR=1(0x10), FL=1(0x08) -> 0xF8
    // Locked d[2] byte field bit 3 = 0x10 -> byte[2]=0x10 
    uint8_t allOpenLockedData[] = {0xF8, 0x00, 0x10};
    handleReceivedMessage(0x60D, allOpenLockedData, sizeof(allOpenLockedData));
    EXPECT_TRUE(lastDoor_trunk);
    EXPECT_TRUE(lastDoor_rr);
    EXPECT_TRUE(lastDoor_rl);
    EXPECT_TRUE(lastDoor_fr);
    EXPECT_TRUE(lastDoor_fl);
    EXPECT_TRUE(lastLockStatus);

    resetMocks();

    // Just Trunk Open + Unlocked
    uint8_t trunkOpenUnlockedData[] = {0x80, 0x00, 0x00};
    handleReceivedMessage(0x60D, trunkOpenUnlockedData, sizeof(trunkOpenUnlockedData));
    EXPECT_TRUE(lastDoor_trunk);
    EXPECT_FALSE(lastDoor_rr);
    EXPECT_FALSE(lastDoor_rl);
    EXPECT_FALSE(lastDoor_fr);
    EXPECT_FALSE(lastDoor_fl);
    EXPECT_FALSE(lastLockStatus);

    resetMocks();

    // Rear Left Open + Unlocked
    uint8_t rlOpenUnlockedData[] = {0x40, 0x00, 0x00};
    handleReceivedMessage(0x60D, rlOpenUnlockedData, sizeof(rlOpenUnlockedData));
    EXPECT_FALSE(lastDoor_trunk);
    EXPECT_FALSE(lastDoor_rr);
    EXPECT_TRUE(lastDoor_rl);
    EXPECT_FALSE(lastDoor_fr);
    EXPECT_FALSE(lastDoor_fl);
    EXPECT_FALSE(lastLockStatus);

    resetMocks();

    // Rear Right Open + Unlocked
    uint8_t rrOpenUnlockedData[] = {0x20, 0x00, 0x00};
    handleReceivedMessage(0x60D, rrOpenUnlockedData, sizeof(rrOpenUnlockedData));
    EXPECT_FALSE(lastDoor_trunk);
    EXPECT_TRUE(lastDoor_rr);
    EXPECT_FALSE(lastDoor_rl);
    EXPECT_FALSE(lastDoor_fr);
    EXPECT_FALSE(lastDoor_fl);
    EXPECT_FALSE(lastLockStatus);

    resetMocks();

    // Front Left Open + Locked
    uint8_t flOpenLockedData[] = {0x08, 0x00, 0x10};
    handleReceivedMessage(0x60D, flOpenLockedData, sizeof(flOpenLockedData));
    EXPECT_FALSE(lastDoor_trunk);
    EXPECT_FALSE(lastDoor_rr);
    EXPECT_FALSE(lastDoor_rl);
    EXPECT_FALSE(lastDoor_fr);
    EXPECT_TRUE(lastDoor_fl);
    EXPECT_TRUE(lastLockStatus);
}

// Test odometer parsing (bytes 1-3, big-endian, km)
TEST(CanLeafZE1Parsing, Odometer_Parsing) {
    resetMocks();
    uint8_t odoData1[] = {0x00, 0x01, 0xE2, 0x40};
    handleReceivedMessage(0x5C5, odoData1, sizeof(odoData1));
    EXPECT_EQ(lastOdometer_value, 123456u);

    resetMocks();
    // Byte 0 (handbrake etc.) must not affect the value
    uint8_t odoData2[] = {0x04, 0x00, 0x30, 0x39, 0xFF, 0xFF, 0xFF, 0xFF};
    handleReceivedMessage(0x5C5, odoData2, sizeof(odoData2));
    EXPECT_EQ(lastOdometer_value, 12345u);

    resetMocks();
    // Too short frame is ignored
    uint8_t odoShort[] = {0x00, 0x01, 0xE2};
    handleReceivedMessage(0x5C5, odoShort, sizeof(odoShort));
    EXPECT_EQ(lastOdometer_value, 0u);
}

// Test that unknown message IDs are ignored
TEST(CanLeafZE1Parsing, UnknownMessageID) {
    resetMocks();
    
    uint8_t unknownData[] = {0x01, 0x02, 0x03, 0x04};
    handleReceivedMessage(0x999, unknownData, sizeof(unknownData));
    
    EXPECT_EQ(lastSOC_value, -1.0f);
    EXPECT_EQ(lastTemp_value, -100.0f);
    EXPECT_FALSE(carIsAwake);
    EXPECT_FALSE(lastCharging_value);
    EXPECT_EQ(lastChargerState_value, ChargerState::IDLE);
    EXPECT_FALSE(lastHVAC_value);
}

// Test nag screen popup detection and one-shot per boot cycle
TEST(CanLeafZE1Parsing, NagScreenPopup_DetectionAndRearm) {
    resetMocks();

    uint8_t displaySeq40[] = {0x10, 0x2A, 0x40, 0x20, 0x0D, 0x00, 0x00, 0x01};
    uint8_t popup62C[]     = {0x10, 0x18, 0x40, 0x20, 0x0D, 0x87, 0x81, 0x85};

    // Unarmed by default (e.g. mid-drive MCU reset): neither 0x628 nor 0x62C triggers
    handleReceivedMessage(0x628, displaySeq40, sizeof(displaySeq40));
    handleReceivedMessage(0x62C, popup62C, sizeof(popup62C));
    EXPECT_EQ(nagScreenPopupCount, 0);

    // Cluster boot init frame (single-frame seq 0) arms popup detection and resets sequence counter to 1
    uint8_t clusterBoot0[] = {0x07, 0x00, 0x00, 0x20, 0x00, 0x01, 0x09, 0x00};
    uint8_t clusterBoot1[] = {0x07, 0x10, 0x00, 0x2C, 0x00, 0x01, 0x09, 0x00};
    handleReceivedMessage(0x683, clusterBoot0, sizeof(clusterBoot0));
    handleReceivedMessage(0x683, clusterBoot1, sizeof(clusterBoot1));
    EXPECT_EQ(nagScreenPopupCount, 0);

    // Earlier 0x628 frames (seq 0x20 and seq 0x30) must not trigger popup callback
    uint8_t displayInit[]  = {0x04, 0x00, 0x00, 0x21, 0xD0, 0xFF, 0xFF, 0xFF};
    uint8_t displayEarly[] = {0x10, 0x09, 0x20, 0x2C, 0x0D, 0x88, 0x02, 0x00};
    uint8_t displaySeq30[] = {0x10, 0x24, 0x30, 0x20, 0x0D, 0x00, 0x00, 0x01};
    handleReceivedMessage(0x628, displayInit, sizeof(displayInit));
    handleReceivedMessage(0x628, displayEarly, sizeof(displayEarly));
    handleReceivedMessage(0x628, displaySeq30, sizeof(displaySeq30));
    EXPECT_EQ(nagScreenPopupCount, 0);

    // 0x628 seq 0x40 triggers popup callback once
    handleReceivedMessage(0x628, displaySeq40, sizeof(displaySeq40));
    EXPECT_EQ(nagScreenPopupCount, 1);

    // Consecutive frames on 0x628 with 0x00 upper nibble in byte 1 and subsequent 0x62C frames must not re-trigger
    uint8_t consecutiveFrame[] = {0x24, 0x00, 0x20, 0x00, 0x20, 0x00, 0x00, 0x00};
    handleReceivedMessage(0x628, consecutiveFrame, sizeof(consecutiveFrame));
    handleReceivedMessage(0x62C, popup62C, sizeof(popup62C));
    EXPECT_EQ(nagScreenPopupCount, 1);

    // Re-arm via 0x628 single-frame boot init (seq 0) and trigger via 0x62C (when radio 0x628 seq 0x40 is absent)
    uint8_t displayRadioOff[] = {0x10, 0x08, 0x30, 0x2A, 0x0D, 0x00, 0x13, 0x24};
    uint8_t displayRadioOffCf[] = {0x21, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    handleReceivedMessage(0x628, displayInit, sizeof(displayInit));
    handleReceivedMessage(0x628, displayRadioOff, sizeof(displayRadioOff));
    handleReceivedMessage(0x628, displayRadioOffCf, sizeof(displayRadioOffCf));
    EXPECT_EQ(nagScreenPopupCount, 1);
    handleReceivedMessage(0x62C, popup62C, sizeof(popup62C));
    EXPECT_EQ(nagScreenPopupCount, 2);
}

// Test DISMISS_NAG sequence timing and rolling sequence counter on 0x683
TEST(CanLeafZE1Parsing, DismissNag_SequenceExecution) {
    resetMocks();

    // Simulate cluster boot init (seq 0 -> 1) and ensure 0xE0/0xF0 frames on 0x683 are ignored
    uint8_t clusterBoot0[] = {0x07, 0x00, 0x00, 0x20, 0x00, 0x01, 0x09, 0x00};
    uint8_t clusterBoot1[] = {0x07, 0x10, 0x00, 0x2C, 0x00, 0x01, 0x09, 0x00};
    uint8_t keepAlive[]    = {0xF0, 0x64, 0x0A, 0x01, 0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t ackFrame[]     = {0xE0, 0x30, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    handleReceivedMessage(0x683, clusterBoot0, sizeof(clusterBoot0));
    handleReceivedMessage(0x683, clusterBoot1, sizeof(clusterBoot1));
    handleReceivedMessage(0x683, keepAlive, sizeof(keepAlive));
    handleReceivedMessage(0x683, ackFrame, sizeof(ackFrame));

    startSequence(CanSequence::DISMISS_NAG, 1000);
    EXPECT_EQ(activeSequence, CanSequence::DISMISS_NAG);

    // Step 0: 1500 ms settle wait (no frames sent during wait)
    EXPECT_EQ(manageCANSequence(1000), CanSeqResult::PROCESSING);
    EXPECT_TRUE(sentCANMessages.empty());
    EXPECT_EQ(manageCANSequence(2499), CanSeqResult::PROCESSING);
    EXPECT_TRUE(sentCANMessages.empty());

    // t = 2500 ms (T + 0 ms): Frame 1 (press, seq 0x20)
    EXPECT_EQ(manageCANSequence(2500), CanSeqResult::PROCESSING);
    ASSERT_EQ(sentCANMessages.size(), 1u);
    const uint8_t expected1[8] = {0x04, 0x20, 0x20, 0x0D, 0x88, 0xFF, 0xFF, 0xFF};
    EXPECT_EQ(sentCANMessages[0].id, 0x683u);
    EXPECT_EQ(0, std::memcmp(sentCANMessages[0].data, expected1, 8));

    // t = 2600 ms (T + 100 ms): Frame 2 (hold, seq 0x30)
    EXPECT_EQ(manageCANSequence(2599), CanSeqResult::PROCESSING);
    EXPECT_EQ(sentCANMessages.size(), 1u);
    EXPECT_EQ(manageCANSequence(2600), CanSeqResult::PROCESSING);
    ASSERT_EQ(sentCANMessages.size(), 2u);
    const uint8_t expected2[8] = {0x04, 0x30, 0x20, 0x0D, 0x88, 0xFF, 0xFF, 0xFF};
    EXPECT_EQ(sentCANMessages[1].id, 0x683u);
    EXPECT_EQ(0, std::memcmp(sentCANMessages[1].data, expected2, 8));

    // t = 2650 ms (T + 150 ms): Frame 3 (release, seq 0x40)
    EXPECT_EQ(manageCANSequence(2649), CanSeqResult::PROCESSING);
    EXPECT_EQ(sentCANMessages.size(), 2u);
    EXPECT_EQ(manageCANSequence(2650), CanSeqResult::PROCESSING);
    ASSERT_EQ(sentCANMessages.size(), 3u);
    const uint8_t expected3[8] = {0x04, 0x40, 0x20, 0x0D, 0x08, 0xFF, 0xFF, 0xFF};
    EXPECT_EQ(sentCANMessages[2].id, 0x683u);
    EXPECT_EQ(0, std::memcmp(sentCANMessages[2].data, expected3, 8));

    // t = 2700 ms: sequence finishes
    EXPECT_EQ(manageCANSequence(2700), CanSeqResult::SEQUENCE_FINISHED);
    EXPECT_EQ(activeSequence, CanSequence::NONE);
}

// Test nag screen dismissal deferred while car is in reverse (reverse camera active)
TEST(CanLeafZE1Parsing, NagScreenPopup_DeferredWhileInReverse) {
    resetMocks();

    uint8_t clusterBoot0[]  = {0x07, 0x00, 0x00, 0x20, 0x00, 0x01, 0x09, 0x00};
    uint8_t displayInit[]   = {0x04, 0x00, 0x00, 0x21, 0xD0, 0xFF, 0xFF, 0xFF};
    uint8_t displaySeq40[]  = {0x10, 0x2A, 0x40, 0x20, 0x0D, 0x00, 0x00, 0x01};
    uint8_t popup62CInit[]  = {0x03, 0x00, 0x00, 0x21, 0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t popup62C[]      = {0x10, 0x18, 0x40, 0x20, 0x0D, 0x87, 0x81, 0x85};
    uint8_t shifterPark[]   = {0x08, 0x00, 0x00};
    uint8_t shifterTrans[]  = {0x00, 0x00, 0x00};
    uint8_t shifterRev[]    = {0x10, 0x00, 0x00};
    uint8_t shifterDrive[]  = {0x20, 0x00, 0x00};

    // Boot init in Park, then immediate shift through transition (0x00) into Reverse (0x10)
    handleReceivedMessage(0x683, clusterBoot0, sizeof(clusterBoot0));
    handleReceivedMessage(0x628, displayInit, sizeof(displayInit));
    handleReceivedMessage(0x421, shifterPark, sizeof(shifterPark));
    handleReceivedMessage(0x421, shifterTrans, sizeof(shifterTrans));
    handleReceivedMessage(0x421, shifterRev, sizeof(shifterRev));
    EXPECT_EQ(nagScreenPopupCount, 0);

    // Both 0x628 (seq 0x40) and 0x62C arrive while reverse camera is active: must defer, not trigger
    handleReceivedMessage(0x628, displaySeq40, sizeof(displaySeq40));
    handleReceivedMessage(0x62C, popup62CInit, sizeof(popup62CInit));
    handleReceivedMessage(0x62C, popup62C, sizeof(popup62C));
    EXPECT_EQ(nagScreenPopupCount, 0);

    // Passing through gate transition (0x00) out of Reverse must wait for engaged non-reverse gear
    handleReceivedMessage(0x421, shifterTrans, sizeof(shifterTrans));
    EXPECT_EQ(nagScreenPopupCount, 0);

    // Engaging Drive (0x20) exits reverse camera and triggers nag screen popup dismissal once
    handleReceivedMessage(0x421, shifterDrive, sizeof(shifterDrive));
    EXPECT_EQ(nagScreenPopupCount, 1);

    // Subsequent reverse/drive shifts in the same driving session must not re-trigger
    handleReceivedMessage(0x421, shifterRev, sizeof(shifterRev));
    handleReceivedMessage(0x421, shifterDrive, sizeof(shifterDrive));
    EXPECT_EQ(nagScreenPopupCount, 1);
}

// Test shifting into reverse while DISMISS_NAG sequence is waiting aborts and re-triggers on exit
TEST(CanLeafZE1Parsing, NagScreenPopup_ReverseAbortsActiveDismissAndRetriggers) {
    resetMocks();

    uint8_t clusterBoot0[] = {0x07, 0x00, 0x00, 0x20, 0x00, 0x01, 0x09, 0x00};
    uint8_t displaySeq40[] = {0x10, 0x2A, 0x40, 0x20, 0x0D, 0x00, 0x00, 0x01};
    uint8_t shifterRev[]   = {0x10, 0x00, 0x00};
    uint8_t shifterDrive[] = {0x20, 0x00, 0x00};

    handleReceivedMessage(0x683, clusterBoot0, sizeof(clusterBoot0));
    handleReceivedMessage(0x628, displaySeq40, sizeof(displaySeq40));
    EXPECT_EQ(nagScreenPopupCount, 1);

    // Start DISMISS_NAG sequence (in 1500 ms settle wait)
    startSequence(CanSequence::DISMISS_NAG, 1000);
    EXPECT_EQ(activeSequence, CanSequence::DISMISS_NAG);
    EXPECT_EQ(manageCANSequence(1500), CanSeqResult::PROCESSING);
    EXPECT_TRUE(sentCANMessages.empty());

    // Driver shifts into Reverse during the 1500 ms wait: sequence is aborted and deferred
    handleReceivedMessage(0x421, shifterRev, sizeof(shifterRev));
    EXPECT_EQ(activeSequence, CanSequence::NONE);
    EXPECT_EQ(manageCANSequence(2500), CanSeqResult::IDLE);
    EXPECT_TRUE(sentCANMessages.empty());

    // Driver shifts out of Reverse into Drive: popup callback fires again
    handleReceivedMessage(0x421, shifterDrive, sizeof(shifterDrive));
    EXPECT_EQ(nagScreenPopupCount, 2);
}

// Test AV-CAN 0x62C multi-frame GPS data assembly and bitstream coordinate parsing
TEST(CanLeafZE1Parsing, AVCanGPS_MultiFrameParsing) {
    resetMocks();

    // Synthetic 0x62C multi-frame GPS message (60° 10' 10.800" N, 24° 57' 8.100" E)
    uint8_t ff[]  = {0x10, 0x18, 0x10, 0x20, 0x0D, 0x87, 0x81, 0x45};
    uint8_t cf1[] = {0x21, 0x46, 0x03, 0x07, 0x23, 0xF4, 0x80, 0x00};
    uint8_t cf2[] = {0x22, 0x00, 0x08, 0x07, 0xEA, 0xAD, 0xC1, 0xB9};
    uint8_t cf3[] = {0x23, 0x40, 0x00, 0x00, 0x08, 0xFF, 0xFF, 0xFF};

    handleReceivedMessage(0x62C, ff, sizeof(ff));
    handleReceivedMessage(0x62C, cf1, sizeof(cf1));
    handleReceivedMessage(0x62C, cf2, sizeof(cf2));
    EXPECT_EQ(gpsDataUpdateCount, 0);

    handleReceivedMessage(0x62C, cf3, sizeof(cf3));
    EXPECT_EQ(gpsDataUpdateCount, 1);

    EXPECT_EQ(lastGpsData_value.lat_deg, 60u);
    EXPECT_EQ(lastGpsData_value.lat_min, 10u);
    EXPECT_EQ(lastGpsData_value.lat_ms, 10800u);
    EXPECT_EQ(lastGpsData_value.lon_deg, 24u);
    EXPECT_EQ(lastGpsData_value.lon_min, 57u);
    EXPECT_EQ(lastGpsData_value.lon_ms, 8100u);
    EXPECT_NEAR(lastGpsData_value.latitude, 60.169667, 1e-6);
    EXPECT_NEAR(lastGpsData_value.longitude, 24.952250, 1e-6);
}

// Test AV-CAN 0x62C GPS assembly with interleaved control frames and non-GPS multi-frame messages
TEST(CanLeafZE1Parsing, AVCanGPS_InterleavedAndNonGpsFrames) {
    resetMocks();

    // Non-GPS multi-frame message on 0x62C (len 0x1F) must be ignored
    uint8_t otherFf[]  = {0x10, 0x1F, 0x28, 0x46, 0x61, 0x31, 0x30, 0x38};
    uint8_t otherCf1[] = {0x21, 0x32, 0x30, 0x30, 0x30, 0x30, 0x30, 0x34};
    uint8_t otherCf2[] = {0x22, 0x32, 0x35, 0x00, 0x00, 0x00, 0x00, 0x00};
    uint8_t otherCf3[] = {0x23, 0x00, 0x00, 0x00, 0x30, 0x30, 0x34, 0x00};
    handleReceivedMessage(0x62C, otherFf, sizeof(otherFf));
    handleReceivedMessage(0x62C, otherCf1, sizeof(otherCf1));
    handleReceivedMessage(0x62C, otherCf2, sizeof(otherCf2));
    handleReceivedMessage(0x62C, otherCf3, sizeof(otherCf3));
    EXPECT_EQ(gpsDataUpdateCount, 0);

    // Incomplete GPS message aborted by a single-frame 0x62C message (61° 29' 54.000" N, 23° 45' 36.000" E)
    uint8_t gpsFf[]  = {0x10, 0x18, 0x60, 0x20, 0x0D, 0x87, 0xA3, 0xBA};
    uint8_t gpsCf1[] = {0x21, 0x5E, 0x02, 0xE5, 0xB1, 0x94, 0x00, 0x00};
    uint8_t gpsCf2[] = {0x22, 0x60, 0x98, 0x07, 0xEA, 0xAE, 0x4E, 0x4C};
    uint8_t gpsCf3[] = {0x23, 0x00, 0x00, 0x35, 0x08, 0xFF, 0xFF, 0xFF};
    uint8_t singleFrame[] = {0x07, 0x70, 0x46, 0x4D, 0x00, 0x00, 0x00, 0x00};

    handleReceivedMessage(0x62C, gpsFf, sizeof(gpsFf));
    handleReceivedMessage(0x62C, gpsCf1, sizeof(gpsCf1));
    handleReceivedMessage(0x62C, singleFrame, sizeof(singleFrame));
    handleReceivedMessage(0x62C, gpsCf2, sizeof(gpsCf2));
    handleReceivedMessage(0x62C, gpsCf3, sizeof(gpsCf3));
    EXPECT_EQ(gpsDataUpdateCount, 0);

    // Valid GPS message with interleaved 0xF0 keep-alive and 0xE0 ACK frames
    uint8_t keepAlive[] = {0xF0, 0x23, 0x0A, 0x01, 0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t ackFrame[]  = {0xE0, 0x20, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

    handleReceivedMessage(0x62C, gpsFf, sizeof(gpsFf));
    handleReceivedMessage(0x62C, keepAlive, sizeof(keepAlive));
    handleReceivedMessage(0x62C, gpsCf1, sizeof(gpsCf1));
    handleReceivedMessage(0x62C, gpsCf2, sizeof(gpsCf2));
    handleReceivedMessage(0x62C, ackFrame, sizeof(ackFrame));
    handleReceivedMessage(0x62C, gpsCf3, sizeof(gpsCf3));
    EXPECT_EQ(gpsDataUpdateCount, 1);

    EXPECT_EQ(lastGpsData_value.lat_deg, 61u);
    EXPECT_EQ(lastGpsData_value.lat_min, 29u);
    EXPECT_EQ(lastGpsData_value.lat_ms, 54000u);
    EXPECT_EQ(lastGpsData_value.lon_deg, 23u);
    EXPECT_EQ(lastGpsData_value.lon_min, 45u);
    EXPECT_EQ(lastGpsData_value.lon_ms, 36000u);
    EXPECT_NEAR(lastGpsData_value.latitude, 61.498333, 1e-6);
    EXPECT_NEAR(lastGpsData_value.longitude, 23.760000, 1e-6);
}

// Test AZE0 button name / hex code parser
TEST(CanLeafZE1Parsing, Aze0Nag_ButtonCodeParsing) {
    EXPECT_EQ(parseAze0NagButtonCode("status"), AZE0_BTN_STATUS);
    EXPECT_EQ(parseAze0NagButtonCode("STATUS"), AZE0_BTN_STATUS);
    EXPECT_EQ(parseAze0NagButtonCode("map"), AZE0_BTN_MAP);
    EXPECT_EQ(parseAze0NagButtonCode("fm"), AZE0_BTN_FM_AM);
    EXPECT_EQ(parseAze0NagButtonCode("FM"), AZE0_BTN_FM_AM);
    EXPECT_EQ(parseAze0NagButtonCode("menu"), AZE0_BTN_MENU);
    EXPECT_EQ(parseAze0NagButtonCode("ze"), AZE0_BTN_ZERO_EMISSION);
    EXPECT_EQ(parseAze0NagButtonCode("cd"), AZE0_BTN_CD);
    EXPECT_EQ(parseAze0NagButtonCode("aux"), AZE0_BTN_AUX);
    EXPECT_EQ(parseAze0NagButtonCode("0xB1"), 0xB1u);
    EXPECT_EQ(parseAze0NagButtonCode("0x80"), 0x80u);
    EXPECT_EQ(parseAze0NagButtonCode("0xff"), 0xFFu);

    EXPECT_EQ(parseAze0NagButtonCode(nullptr), 0u);
    EXPECT_EQ(parseAze0NagButtonCode(""), 0u);
    EXPECT_EQ(parseAze0NagButtonCode("invalid"), 0u);
    EXPECT_EQ(parseAze0NagButtonCode("0x"), 0u);
    EXPECT_EQ(parseAze0NagButtonCode("0x7F"), 0u);
    EXPECT_EQ(parseAze0NagButtonCode("0x100"), 0u);
    EXPECT_EQ(parseAze0NagButtonCode("0xB1Z"), 0u);
    EXPECT_EQ(parseAze0NagButtonCode("0x+B1"), 0u);
    EXPECT_EQ(parseAze0NagButtonCode("0x B1"), 0u);
}

// Test 0x601 collision guard: AZE0 AV-CAN 0x601 keep-alive/ACK must not set carIsAwake
TEST(CanLeafZE1Parsing, Aze0Nag_601DoesNotFalselyWakeCar) {
    resetMocks();

    uint8_t aze0KeepAlive601[] = {0xF0, 0x20, 0x0A, 0x01, 0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t aze0Ack601[]       = {0xE0, 0x30, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    handleReceivedMessage(0x601, aze0KeepAlive601, sizeof(aze0KeepAlive601));
    handleReceivedMessage(0x601, aze0Ack601, sizeof(aze0Ack601));
    EXPECT_FALSE(carIsAwake);

    // ZE1 IT-CAN wakeup 0x601 (83 C0) still wakes the car
    uint8_t ze1Wake601[] = {0x83, 0xC0};
    handleReceivedMessage(0x601, ze1Wake601, sizeof(ze1Wake601));
    EXPECT_TRUE(carIsAwake);
}

// Test AZE0 wake delay, one-shot dismissal, bus sleep re-arm, and zero ZE1 cross-talk
TEST(CanLeafZE1Parsing, Aze0Nag_WakeDelayAndSleepRearm) {
    resetMocks();
    setAze0NagConfig(AZE0_NAG_DEFAULT_BUTTON, 9000, 3);

    // Ensure state machine starts clean in SLEEPING after >5s silence
    EXPECT_EQ(manageCANSequence(100000), CanSeqResult::IDLE);

    uint8_t aze0Idle681[] = {0xF0, 0x20, 0x0A, 0x01, 0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t aze0Idle601[] = {0xF0, 0x20, 0x0A, 0x01, 0xFF, 0xFF, 0xFF, 0xFF};

    // First 0x681 at t = 110000 ms starts the 9000 ms countdown
    handleReceivedMessage(0x681, aze0Idle681, sizeof(aze0Idle681));
    handleReceivedMessage(0x601, aze0Idle601, sizeof(aze0Idle601));
    EXPECT_EQ(manageCANSequence(110000), CanSeqResult::IDLE);
    EXPECT_EQ(aze0NagScreenPopupCount, 0);
    EXPECT_EQ(nagScreenPopupCount, 0);
    EXPECT_FALSE(carIsAwake);

    // Periodic keep-alives every 500 ms until t = 118500 ms must not trigger early
    for (unsigned long t = 110500; t <= 118500; t += 500) {
        handleReceivedMessage(0x681, aze0Idle681, sizeof(aze0Idle681));
        EXPECT_EQ(manageCANSequence(t), CanSeqResult::IDLE);
    }
    EXPECT_EQ(aze0NagScreenPopupCount, 0);

    // At t = 119000 ms (9000 ms elapsed): triggers AZE0 nag dismiss once
    handleReceivedMessage(0x681, aze0Idle681, sizeof(aze0Idle681));
    EXPECT_EQ(manageCANSequence(119000), CanSeqResult::IDLE);
    EXPECT_EQ(aze0NagScreenPopupCount, 1);
    EXPECT_EQ(nagScreenPopupCount, 0);

    // Continued driving keep-alives must not re-trigger
    for (unsigned long t = 119500; t <= 130000; t += 500) {
        handleReceivedMessage(0x681, aze0Idle681, sizeof(aze0Idle681));
        EXPECT_EQ(manageCANSequence(t), CanSeqResult::IDLE);
    }
    EXPECT_EQ(aze0NagScreenPopupCount, 1);

    // Car turns off: 5000 ms without 0x681 returns to SLEEPING
    EXPECT_EQ(manageCANSequence(134999), CanSeqResult::IDLE);
    EXPECT_EQ(manageCANSequence(135000), CanSeqResult::IDLE);

    // Next power-on at t = 140000 ms re-triggers after 9000 ms (t = 149000 ms)
    handleReceivedMessage(0x681, aze0Idle681, sizeof(aze0Idle681));
    EXPECT_EQ(manageCANSequence(140000), CanSeqResult::IDLE);
    for (unsigned long t = 140500; t <= 148500; t += 500) {
        handleReceivedMessage(0x681, aze0Idle681, sizeof(aze0Idle681));
        EXPECT_EQ(manageCANSequence(t), CanSeqResult::IDLE);
    }
    EXPECT_EQ(aze0NagScreenPopupCount, 1);
    handleReceivedMessage(0x681, aze0Idle681, sizeof(aze0Idle681));
    EXPECT_EQ(manageCANSequence(149000), CanSeqResult::IDLE);
    EXPECT_EQ(aze0NagScreenPopupCount, 2);

    // Leave AZE0 state machine in SLEEPING
    EXPECT_EQ(manageCANSequence(160000), CanSeqResult::IDLE);
}

// Test AZE0 DISMISS_NAG_AZE0 sequence execution (3-frame default, 4-frame, 1-frame, and seq wrap)
TEST(CanLeafZE1Parsing, Aze0Nag_SequenceExecutionAndOptions) {
    resetMocks();

    // Sync sequence counter to 6 via 0x601 ACK so we also test 7 -> 1 wrap-around
    uint8_t ackSeq6[] = {0xE0, 0x60, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    handleReceivedMessage(0x601, ackSeq6, sizeof(ackSeq6));

    // 1) Default 3-frame Status button (0xB1 press, 0xB1 press, 0x31 release)
    setAze0NagConfig(AZE0_BTN_STATUS, 9000, 3);
    startSequence(CanSequence::DISMISS_NAG_AZE0, 200000);
    EXPECT_EQ(activeSequence, CanSequence::DISMISS_NAG_AZE0);

    // t = 200000: Frame 1 (press, seq 0x70)
    EXPECT_EQ(manageCANSequence(200000), CanSeqResult::PROCESSING);
    ASSERT_EQ(sentCANMessages.size(), 1u);
    const uint8_t expStatus1[8] = {0x04, 0x70, 0x40, 0x0D, 0xB1, 0xFF, 0xFF, 0xFF};
    EXPECT_EQ(sentCANMessages[0].id, 0x681u);
    EXPECT_EQ(0, std::memcmp(sentCANMessages[0].data, expStatus1, 8));

    // t = 200100: Frame 2 (press, seq wraps 7 -> 1 = 0x10)
    EXPECT_EQ(manageCANSequence(200099), CanSeqResult::PROCESSING);
    EXPECT_EQ(sentCANMessages.size(), 1u);
    EXPECT_EQ(manageCANSequence(200100), CanSeqResult::PROCESSING);
    ASSERT_EQ(sentCANMessages.size(), 2u);
    const uint8_t expStatus2[8] = {0x04, 0x10, 0x40, 0x0D, 0xB1, 0xFF, 0xFF, 0xFF};
    EXPECT_EQ(0, std::memcmp(sentCANMessages[1].data, expStatus2, 8));

    // t = 200200: Frame 3 (release 0x31, seq 0x20)
    EXPECT_EQ(manageCANSequence(200200), CanSeqResult::PROCESSING);
    ASSERT_EQ(sentCANMessages.size(), 3u);
    const uint8_t expStatus3[8] = {0x04, 0x20, 0x40, 0x0D, 0x31, 0xFF, 0xFF, 0xFF};
    EXPECT_EQ(0, std::memcmp(sentCANMessages[2].data, expStatus3, 8));

    // t = 200250: sequence finishes
    EXPECT_EQ(manageCANSequence(200250), CanSeqResult::SEQUENCE_FINISHED);
    EXPECT_EQ(activeSequence, CanSequence::NONE);

    // 2) 1-frame FM/AM option (matches nowo.js single press frame)
    sentCANMessages.clear();
    setAze0NagConfig(AZE0_BTN_FM_AM, 9000, 1);
    startSequence(CanSequence::DISMISS_NAG_AZE0, 201000);
    EXPECT_EQ(manageCANSequence(201000), CanSeqResult::PROCESSING);
    ASSERT_EQ(sentCANMessages.size(), 1u);
    const uint8_t expFm1[8] = {0x04, 0x30, 0x40, 0x0D, 0xA3, 0xFF, 0xFF, 0xFF};
    EXPECT_EQ(sentCANMessages[0].id, 0x681u);
    EXPECT_EQ(0, std::memcmp(sentCANMessages[0].data, expFm1, 8));
    EXPECT_EQ(manageCANSequence(201050), CanSeqResult::SEQUENCE_FINISHED);
    EXPECT_EQ(sentCANMessages.size(), 1u);

    // 3) 4-frame Map option (3 press + 1 release, matches DBC 4-message pattern)
    sentCANMessages.clear();
    setAze0NagConfig(AZE0_BTN_MAP, 9000, 4);
    startSequence(CanSequence::DISMISS_NAG_AZE0, 202000);
    EXPECT_EQ(manageCANSequence(202000), CanSeqResult::PROCESSING);
    EXPECT_EQ(manageCANSequence(202100), CanSeqResult::PROCESSING);
    EXPECT_EQ(manageCANSequence(202200), CanSeqResult::PROCESSING);
    EXPECT_EQ(manageCANSequence(202300), CanSeqResult::PROCESSING);
    EXPECT_EQ(manageCANSequence(202350), CanSeqResult::SEQUENCE_FINISHED);
    ASSERT_EQ(sentCANMessages.size(), 4u);
    EXPECT_EQ(sentCANMessages[0].data[4], 0x8Cu);
    EXPECT_EQ(sentCANMessages[1].data[4], 0x8Cu);
    EXPECT_EQ(sentCANMessages[2].data[4], 0x8Cu);
    EXPECT_EQ(sentCANMessages[3].data[4], 0x0Cu); // release

    // Restore defaults
    setAze0NagConfig(AZE0_NAG_DEFAULT_BUTTON, AZE0_NAG_DEFAULT_DELAY_MS, AZE0_NAG_DEFAULT_FRAMES);
}

// Test manual physical bezel button press cancels AZE0 auto-dismiss
TEST(CanLeafZE1Parsing, Aze0Nag_ManualButtonCancelsAutoDismiss) {
    resetMocks();
    setAze0NagConfig(AZE0_NAG_DEFAULT_BUTTON, 9000, 3);
    EXPECT_EQ(manageCANSequence(300000), CanSeqResult::IDLE);

    uint8_t aze0Idle681[]   = {0xF0, 0x20, 0x0A, 0x01, 0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t userMapPress[]  = {0x04, 0x50, 0x40, 0x0D, 0x8C, 0xFF, 0xFF, 0xFF};

    // Wake up at t = 310000
    handleReceivedMessage(0x681, aze0Idle681, sizeof(aze0Idle681));
    EXPECT_EQ(manageCANSequence(310000), CanSeqResult::IDLE);

    // Driver presses Map manually at t = 313000
    handleReceivedMessage(0x681, userMapPress, sizeof(userMapPress));
    EXPECT_EQ(manageCANSequence(313000), CanSeqResult::IDLE);

    // Keep-alives past 9 s delay must NOT trigger auto-dismiss
    for (unsigned long t = 313500; t <= 322000; t += 500) {
        handleReceivedMessage(0x681, aze0Idle681, sizeof(aze0Idle681));
        EXPECT_EQ(manageCANSequence(t), CanSeqResult::IDLE);
    }
    EXPECT_EQ(aze0NagScreenPopupCount, 0);

    // Return to SLEEPING
    EXPECT_EQ(manageCANSequence(330000), CanSeqResult::IDLE);
}

// Test AZE0 nag dismissal deferred while car is in Reverse and aborted if shifted into Reverse
TEST(CanLeafZE1Parsing, Aze0Nag_DeferredAndAbortedInReverse) {
    resetMocks();
    setAze0NagConfig(AZE0_NAG_DEFAULT_BUTTON, 2000, 3);
    EXPECT_EQ(manageCANSequence(400000), CanSeqResult::IDLE);

    uint8_t aze0Idle681[]  = {0xF0, 0x20, 0x0A, 0x01, 0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t shifterRev[]   = {0x10, 0x00, 0x00};
    uint8_t shifterDrive[] = {0x20, 0x00, 0x00};

    // Wake up and shift into Reverse before delay expires
    handleReceivedMessage(0x681, aze0Idle681, sizeof(aze0Idle681));
    EXPECT_EQ(manageCANSequence(410000), CanSeqResult::IDLE);
    handleReceivedMessage(0x421, shifterRev, sizeof(shifterRev));

    // Delay expires at t = 412000 while in Reverse -> must defer
    handleReceivedMessage(0x681, aze0Idle681, sizeof(aze0Idle681));
    EXPECT_EQ(manageCANSequence(412000), CanSeqResult::IDLE);
    EXPECT_EQ(aze0NagScreenPopupCount, 0);

    // Exit Reverse into Drive -> triggers AZE0 nag dismiss immediately
    handleReceivedMessage(0x421, shifterDrive, sizeof(shifterDrive));
    EXPECT_EQ(aze0NagScreenPopupCount, 1);

    // Shifting into Reverse mid-sequence aborts DISMISS_NAG_AZE0 and re-triggers on exit
    startSequence(CanSequence::DISMISS_NAG_AZE0, 412500);
    EXPECT_EQ(manageCANSequence(412500), CanSeqResult::PROCESSING);
    EXPECT_EQ(sentCANMessages.size(), 1u);

    handleReceivedMessage(0x421, shifterRev, sizeof(shifterRev));
    EXPECT_EQ(activeSequence, CanSequence::NONE);
    EXPECT_EQ(manageCANSequence(412600), CanSeqResult::IDLE);
    EXPECT_EQ(sentCANMessages.size(), 1u);

    handleReceivedMessage(0x421, shifterDrive, sizeof(shifterDrive));
    EXPECT_EQ(aze0NagScreenPopupCount, 2);

    // Restore defaults and sleep state
    setAze0NagConfig(AZE0_NAG_DEFAULT_BUTTON, AZE0_NAG_DEFAULT_DELAY_MS, AZE0_NAG_DEFAULT_FRAMES);
    EXPECT_EQ(manageCANSequence(430000), CanSeqResult::IDLE);
}


