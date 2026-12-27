#ifndef CAN_LEAF_ZE1_H
#define CAN_LEAF_ZE1_H

#include "canInterface.h"
#include "vehicleTypes.h"

// Leaf readout messages
inline constexpr CANMessage<2> raw_soc_readout = {0x55B};
inline constexpr CANMessage<1> cabin_temp_readout = {0x54F};
inline constexpr CANMessage<0> car_awake_readout = {0x601};
inline constexpr CANMessage<6> charger_status_readout = {0x390};
inline constexpr CANMessage<2> hvac_status_readout = {0x54B};
inline constexpr CANMessage<5> hvac_setpoint_readout = {0x54A};
inline constexpr CANMessage<3> doors_and_locks_readout = {0x60D};
inline constexpr CANMessage<4> odometer_readout = {0x5C5};
inline constexpr CANMessage<1> shifter_status_readout = {0x421};
inline constexpr CANMessage<2> steering_wheel_button_readout = {0x683};
inline constexpr CANMessage<5> av_display_status_readout = {0x628};
inline constexpr CANMessage<5> av_popup_status_readout = {0x62C};
inline constexpr CANMessage<5> av_gps_readout = {0x62C};
inline constexpr CANMessage<5> aze0_panel_button_readout = {0x681};

// Leaf can messages
inline constexpr CANMessage<1> wakeup_data       = {0x68C, {0x00}};                  // Wakeup ping
inline constexpr CANMessage<4> hvac_init         = {0x56E, {0x46, 0x08, 0x00, 0x00}}; // HVAC init
inline constexpr CANMessage<4> idle_data         = {0x56E, {0x86, 0x00, 0x00, 0x00}}; // Go to sleep
inline constexpr CANMessage<4> hvac_on_data      = {0x56E, {0x4E, 0x08, 0x00, 0x00}}; // HVAC ON
inline constexpr CANMessage<4> hvac_on_idle      = {0x56E, {0x8E, 0x00, 0x00, 0x00}}; // Stop HVAC ON
inline constexpr CANMessage<4> start_charge_data = {0x56E, {0x66, 0x08, 0x00, 0x00}}; // Charging ON
inline constexpr CANMessage<4> interrupt_data    = {0x56E, {0x96, 0x00, 0x00, 0x00}}; // Interrupt action
inline constexpr CANMessage<4> hvac_off_data     = {0x56E, {0x56, 0x08, 0x00, 0x00}}; // HVAC OFF
inline constexpr CANMessage<4> unlock_doors_data = {0x56E, {0x11, 0x00, 0x00, 0x00}}; // Unlock doors
inline constexpr CANMessage<4> lock_doors_data   = {0x56E, {0x60, 0x80, 0x00, 0x00}}; // Lock doors
inline constexpr CANMessage<8> steering_wheel_button_phone_press   = {0x683, {0x04, 0x20, 0x20, 0x0D, 0x88, 0xFF, 0xFF, 0xFF}};
inline constexpr CANMessage<8> steering_wheel_button_phone_release = {0x683, {0x04, 0x40, 0x20, 0x0D, 0x08, 0xFF, 0xFF, 0xFF}};
inline constexpr CANMessage<8> aze0_panel_button_cmd               = {0x681, {0x04, 0x20, 0x40, 0x0D, 0xB1, 0xFF, 0xFF, 0xFF}};

// ===== CAN Field Definitions (bit 0 = MSB of byte 0) =====
inline constexpr CANField soc_field              = { 0, 10 };
inline constexpr CANField cabin_temp_field       = { 0, 8 };
inline constexpr CANField cStatus_field          = { 41, 6 };
inline constexpr CANField qc_state_field         = { 33, 1 };
inline constexpr CANField vg_state_field         = { 0, 4 };
inline constexpr CANField chargeVolt_field       = { 27, 2 };
inline constexpr CANField hvac_state_field       = { 8, 8 };  // Byte 1 of 0x54B
inline constexpr CANField hvac_bit0_field        = { 15, 1 };
inline constexpr CANField hvac_bit4_field        = { 11, 1 };
inline constexpr CANField hvac_bit5_field        = { 10, 1 };
inline constexpr CANField hvac_setpoint_field    = { 32, 8 };
inline constexpr CANField fan_speed_field        = { 34, 3 }; // Bits 5, 4, 3 (MSB bit 7 is 32)
inline constexpr CANField ventilation_mode_field = { 16, 8 }; // Byte 2 contains ventilation mode
inline constexpr CANField door_trunk_field       = { 0, 1 };
inline constexpr CANField door_rl_field          = { 1, 1 };
inline constexpr CANField door_rr_field          = { 2, 1 };
inline constexpr CANField door_fr_field          = { 3, 1 };
inline constexpr CANField door_fl_field          = { 4, 1 };
inline constexpr CANField locked_field           = { 19, 1 };
inline constexpr CANField odometer_field         = { 8, 24 };  // Bytes 1..3 of 0x5C5, big-endian, km
inline constexpr CANField shifter_state_field    = { 0, 8 };  // Byte 0 of 0x421
inline constexpr CANField av_frame_type_field    = { 0, 4 };  // Upper nibble of byte 0 on AV-CAN frames
inline constexpr CANField av_header_byte_field   = { 0, 8 };  // Byte 0 on AV-CAN frames
inline constexpr CANField av_seq_nibble_field    = { 8, 4 };  // Upper nibble of byte 1 on single-frame AV-CAN messages
inline constexpr CANField av_ff_len_byte_field   = { 8, 8 };  // Byte 1 payload length on multi-frame AV-CAN first frames
inline constexpr CANField av_ff_seq_byte_field   = { 16, 8 }; // Byte 2 sequence byte on multi-frame AV-CAN first frames
inline constexpr CANField av_ff_cmd_field        = { 24, 16 }; // Bytes 3..4 command ID on multi-frame AV-CAN first frames
inline constexpr CANField av_ff_msg_type_field   = { 24, 8 };  // Byte 3 message type on multi-frame AV-CAN first frames
inline constexpr CANField aze0_status2_field     = { 16, 8 };  // Byte 2 on AZE0 0x681 (0x40 = button, 0x20 = power, 0x0A = idle)
inline constexpr CANField aze0_button_active_field = { 24, 8 }; // Byte 3 on AZE0 0x681 (0x0D = button press ongoing, 0x01 = idle)
inline constexpr CANField av_gps_status_field    = { 16, 11 }; // Bits 16..26 GPS status / satellites / sign bits in 0x62C payload
inline constexpr CANField av_gps_lat_deg_field   = { 27, 8 };  // Bits 27..34 latitude degrees in 0x62C payload
inline constexpr CANField av_gps_lat_min_field   = { 35, 8 };  // Bits 35..42 latitude minutes in 0x62C payload
inline constexpr CANField av_gps_lat_ms_field    = { 43, 16 }; // Bits 43..58 latitude milli-arcseconds in 0x62C payload
inline constexpr CANField av_gps_lon_deg_field   = { 59, 8 };  // Bits 59..66 longitude degrees in 0x62C payload
inline constexpr CANField av_gps_lon_min_field   = { 67, 8 };  // Bits 67..74 longitude minutes in 0x62C payload
inline constexpr CANField av_gps_lon_ms_field    = { 75, 16 }; // Bits 75..90 longitude milli-arcseconds in 0x62C payload

// ===== Message-Specific Constants =====
// Charger status (0x390)
inline constexpr uint8_t CHARGER_VG_STATE_ACTIVE   = 0x09;
inline constexpr uint8_t CHARGER_STATUS_QC         = 0x01;
inline constexpr uint8_t CHARGER_STATUS_FINISHED   = 0x02;
inline constexpr uint8_t CHARGER_STATUS_AC         = 0x04;
inline constexpr uint8_t CHARGER_STATUS_WAITING    = 0x0C;

// HVAC status (0x54B) and command (0x56E)
inline constexpr uint8_t HVAC_STATE_OFF_1          = 0x04;
inline constexpr uint8_t HVAC_STATE_OFF_2          = 0x08;
inline constexpr uint8_t VENT_MODE_OFF             = 0x80;
inline constexpr uint8_t VENT_MODE_FACE            = 0x88;
inline constexpr uint8_t VENT_MODE_FACE_FEET       = 0x90;
inline constexpr uint8_t VENT_MODE_FEET            = 0x98;
inline constexpr uint8_t VENT_MODE_WINDSCREEN_FEET = 0xA0;
inline constexpr uint8_t VENT_MODE_WINDSCREEN      = 0xA8;
inline constexpr uint8_t HVAC_CMD_SETPOINT_BYTE    = 2;
inline constexpr float   HVAC_CMD_SETPOINT_SCALE   = 2.0f;

// Shifter status (0x421)
inline constexpr uint8_t SHIFTER_STATE_TRANSITION   = 0x00;
inline constexpr uint8_t SHIFTER_STATE_REVERSE      = 0x10;

// AV-CAN (0x683 / 0x628 / 0x62C) nag screen dismissal
inline constexpr uint8_t  AV_FRAME_TYPE_SINGLE     = 0x00;
inline constexpr uint8_t  AV_FIRST_FRAME_HEADER    = 0x10;
inline constexpr uint8_t  AV_KEEPALIVE_HEADER      = 0xF0;
inline constexpr uint8_t  AV_ACK_HEADER            = 0xE0;
inline constexpr uint8_t  AV_SEQ_BOOT_INIT         = 0;
inline constexpr uint8_t  AV_SEQ_MIN               = 1;
inline constexpr uint8_t  AV_SEQ_MAX               = 7;
inline constexpr uint8_t  AV_SEQ_NIBBLE_SHIFT      = 4;
inline constexpr uint8_t  AV_CMD_SEQ_BYTE         = 1;
inline constexpr uint8_t  AV_DISPLAY_NAG_READY_SEQ = 0x40;
inline constexpr uint8_t  AV_POPUP_STATUS_LEN      = 0x18;
inline constexpr uint16_t AV_DISPLAY_STATUS_CMD    = 0x200D;

// AZE0 AV-CAN (0x681 / 0x601) nag screen dismissal
inline constexpr uint8_t  AZE0_PANEL_CMD_HEADER       = 0x04;
inline constexpr uint8_t  AZE0_PANEL_STATUS2_BUTTON   = 0x40;
inline constexpr uint8_t  AZE0_PANEL_BUTTON_ACTIVE    = 0x0D;
inline constexpr uint8_t  AZE0_CMD_BUTTON_BYTE        = 4;
inline constexpr uint8_t  AZE0_BUTTON_RELEASE_MASK    = 0x7F;
inline constexpr uint8_t  AZE0_BTN_STATUS             = 0xB1; // 177: Status (release 0x31)
inline constexpr uint8_t  AZE0_BTN_MAP                = 0x8C; // 140: Map (release 0x0C)
inline constexpr uint8_t  AZE0_BTN_FM_AM              = 0xA3; // 163: FM/AM (release 0x23)
inline constexpr uint8_t  AZE0_BTN_MENU               = 0xC4; // 196: Menu (release 0x44)
inline constexpr uint8_t  AZE0_BTN_ZERO_EMISSION      = 0xCC; // 204: Zero Emission (release 0x4C)
inline constexpr uint8_t  AZE0_BTN_CD                 = 0xC8; // 200: CD (release 0x48)
inline constexpr uint8_t  AZE0_BTN_AUX                = 0xAC; // 172: AUX (release 0x2C)
inline constexpr uint8_t  AZE0_NAG_DEFAULT_BUTTON     = AZE0_BTN_STATUS;
inline constexpr uint32_t AZE0_NAG_DEFAULT_DELAY_MS   = 9000;
inline constexpr uint32_t AZE0_NAG_MAX_DELAY_MS       = 60000;
inline constexpr uint8_t  AZE0_NAG_DEFAULT_FRAMES     = 3;
inline constexpr uint8_t  AZE0_NAG_MIN_FRAMES         = 1;
inline constexpr uint8_t  AZE0_NAG_MAX_FRAMES         = 5;
inline constexpr uint32_t AZE0_BUS_SLEEP_TIMEOUT_MS   = 5000;

// AV-CAN (0x62C) GPS multi-frame message
inline constexpr uint8_t  AV_FRAME_TYPE_CONSECUTIVE  = 0x02;
inline constexpr uint8_t  AV_GPS_PAYLOAD_LEN         = 24;
inline constexpr uint8_t  AV_GPS_FF_FRAME_LEN        = 8;
inline constexpr uint8_t  AV_GPS_FF_DATA_OFFSET      = 2;
inline constexpr uint8_t  AV_GPS_FF_DATA_LEN         = 6;
inline constexpr uint8_t  AV_GPS_CF_FRAME_LEN        = 8;
inline constexpr uint8_t  AV_GPS_CF3_MIN_FRAME_LEN   = 5;
inline constexpr uint8_t  AV_GPS_CF_DATA_OFFSET      = 1;
inline constexpr uint8_t  AV_GPS_CF_DATA_LEN         = 7;
inline constexpr uint8_t  AV_GPS_CF3_DATA_LEN        = 4;
inline constexpr uint8_t  AV_GPS_CF1_HEADER          = 0x21;
inline constexpr uint8_t  AV_GPS_CF2_HEADER          = 0x22;
inline constexpr uint8_t  AV_GPS_CF3_HEADER          = 0x23;
inline constexpr uint8_t  AV_GPS_MSG_TYPE            = 0x20;
inline constexpr uint16_t AV_GPS_STATUS_LOCKED       = 0x06C;
inline constexpr double   GPS_MINUTES_PER_DEGREE     = 60.0;
inline constexpr double   GPS_MILLIARCSEC_PER_DEGREE = 3600000.0;

void parse_av_can_gps(const uint8_t payload[AV_GPS_PAYLOAD_LEN], LeafGpsData* gps);

// Scaling definitions
inline constexpr FieldScaling soc_scaling        = {false, 0.1f,   0.0f};
inline constexpr FieldScaling cabin_temp_scaling = {false, 0.5f,  -40.0f};
inline constexpr FieldScaling voltage_scaling    = {false, 110.0f, 0.0f};
inline constexpr FieldScaling setpoint_scaling   = {false, 0.5f,   0.0f};
inline constexpr FieldScaling fan_speed_scaling  = {false, 100.0f/7, 0.0f};

// Readout callbacks (to be called when a message is received, implemented at application side):
void handleRawSOC(float soc);
void handleCabinTemp(float temp);
void handleCarAwake();
void handleChargerStatus(bool isCharging, ChargerState state);
void handleHVACStatus(bool isOn);
void handleHVACSetpoint(float setpoint);
void handleFanSpeed(float speed);
void handleHeatingMode(bool heating, bool cooling);
void handleVentilationMode(VentilationMode mode);
void handleDoorStatus(bool fl, bool fr, bool rl, bool rr, bool trunk);
void handleLockStatus(bool locked);
void handleOdometer(uint32_t km);
void handleNagScreenPopup();
void handleAze0NagScreenPopup();
void handleGPSData(const LeafGpsData& gps);


// Sequence State Machine
enum class CanSequence {
    NONE,
    REFRESH,
    HVAC_ON,
    HVAC_OFF,
    CHARGE_ON,
    UNLOCK_DOORS,
    LOCK_DOORS,
    DISMISS_NAG,
    DISMISS_NAG_AZE0
};

enum class CanSeqResult { IDLE, PROCESSING, WAKE_SUCCESS, WAKE_TIMEOUT, SEQUENCE_FINISHED };

extern CanSequence activeSequence;

// Sequence Payload Modifier Callback Type
typedef void (*SequencePayloadModifier)(uint8_t* data, uint8_t len);

// Application layer payload modifiers
void setHVACTargetTemperature(float setpoint);
uint8_t parseAze0NagButtonCode(const char* name);
void setAze0NagConfig(uint8_t buttonCode, uint32_t delayMs, uint8_t frameCount);

void startSequence(CanSequence seq, unsigned long currentTimeMs);
CanSeqResult manageCANSequence(unsigned long currentTimeMs);

#endif
