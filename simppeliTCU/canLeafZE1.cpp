#include "canLeafZE1.h"
#include <cctype>
#include <cstdlib>
#include <cstring>

// Message parser dispatch
struct MessageParser {
    uint32_t id;
    uint8_t expected_len;
    void (*handler)(const uint8_t* data, uint8_t len);
};

// Helper macro to create parser entries from CANMessage objects
#define CAN_PARSER(msg, handler) { (msg).identifier, decltype(msg)::data_size, handler }

// Message-specific handlers
void handleSOCMessage(const uint8_t* data, uint8_t len) {
    (void)len;
    float soc = extractScaledValue(data, soc_field, soc_scaling);
    handleRawSOC(soc);
}

void handleTempMessage(const uint8_t* data, uint8_t len) {
    float temp = extractScaledValue(data, cabin_temp_field, cabin_temp_scaling);
    handleCabinTemp(temp);
}

static uint8_t internal_aze0_seq_nibble = AV_SEQ_MIN;

void handleCarAwakeMessage(const uint8_t* data, uint8_t len) {
    // On AZE0 AV-CAN, 0x601 is the infotainment keep-alive (0xF0) / ACK (0xE0)
    // paired with 0x681. Do not confuse it with IT-CAN wakeup (0x601: 83 C0).
    if (data != nullptr && len >= 1) {
        uint8_t header = static_cast<uint8_t>(extractBits(data, av_header_byte_field));
        if (header == AV_KEEPALIVE_HEADER) {
            return;
        }
        if (header == AV_ACK_HEADER) {
            if (len >= 2) {
                uint8_t seq = static_cast<uint8_t>(extractBits(data, av_seq_nibble_field));
                if (seq >= AV_SEQ_MIN && seq <= AV_SEQ_MAX) {
                    internal_aze0_seq_nibble = seq;
                }
            }
            return;
        }
    }
    handleCarAwake();
}

void handleChargerMessage(const uint8_t* data, uint8_t len) {
    (void)len;
    uint8_t cStatus = static_cast<uint8_t>(extractBits(data, cStatus_field));
    bool qc_state = extractBool(data, qc_state_field);
    bool vg_state = (extractBits(data, vg_state_field) == CHARGER_VG_STATE_ACTIVE);
    float chargeVoltage = extractScaledValue(data, chargeVolt_field, voltage_scaling);

    bool isCharging = false;
    ChargerState state = ChargerState::IDLE;

    switch (cStatus) {
        case CHARGER_STATUS_QC:
            if (qc_state && !vg_state) { state = ChargerState::CHARGING; isCharging = true; }
            break;
        case CHARGER_STATUS_AC:
            if (chargeVoltage > 0) { state = ChargerState::CHARGING; isCharging = true; }
            else { state = ChargerState::INTERRUPTED; }
            break;
        case CHARGER_STATUS_FINISHED:
            state = ChargerState::FINISHED;
            break;
        case CHARGER_STATUS_WAITING:
            state = ChargerState::WAITING;
            break;
        default:
            break;
    }

    handleChargerStatus(isCharging, state);
}

void handleHVACSetpointMessage(const uint8_t* data, uint8_t len) {
    (void)len;
    float setpoint = extractScaledValue(data, hvac_setpoint_field, setpoint_scaling);
    handleHVACSetpoint(setpoint);
}

VentilationMode decodeVentilationMode(uint8_t byte2) {
    // OVMS implementation: byte 2 of 0x54B message contains ventilation mode
    switch (byte2) {
        case VENT_MODE_OFF:             return VentilationMode::OFF;
        case VENT_MODE_FACE:            return VentilationMode::FACE;
        case VENT_MODE_FACE_FEET:       return VentilationMode::FACE_FEET;
        case VENT_MODE_FEET:            return VentilationMode::FEET;
        case VENT_MODE_WINDSCREEN_FEET: return VentilationMode::WINDSCREEN_FEET;
        case VENT_MODE_WINDSCREEN:      return VentilationMode::WINDSCREEN;
        default:                        return VentilationMode::UNKNOWN;
    }
}

void handleHVACMessage(const uint8_t* data, uint8_t len) {
    (void)len;
    // Extract new metrics
    bool heating = extractBool(data, hvac_bit0_field);
    bool cooling = extractBool(data, hvac_bit4_field) || extractBool(data, hvac_bit5_field);
    float fanSpeed = extractScaledValue(data, fan_speed_field, fan_speed_scaling);
    
    // Extract ventilation mode from byte 2 when present
    VentilationMode ventMode = (len >= 3)
        ? decodeVentilationMode(static_cast<uint8_t>(extractBits(data, ventilation_mode_field)))
        : VentilationMode::UNKNOWN;
    
    // HVAC enabled logic from OVMS
    uint8_t hvacState = static_cast<uint8_t>(extractBits(data, hvac_state_field));
    bool isOn = (hvacState != HVAC_STATE_OFF_2 && hvacState != HVAC_STATE_OFF_1);
    
    handleHVACStatus(isOn);
    handleFanSpeed(fanSpeed);
    handleHeatingMode(heating, cooling);
    handleVentilationMode(ventMode);
}

void handleDoorsAndLocksMessage(const uint8_t* data, uint8_t len) {
    (void)len;
    bool trunk = extractBool(data, door_trunk_field);
    bool rr = extractBool(data, door_rr_field);
    bool rl = extractBool(data, door_rl_field);
    bool fr = extractBool(data, door_fr_field);
    bool fl = extractBool(data, door_fl_field);
    bool locked = extractBool(data, locked_field);

    handleDoorStatus(fl, fr, rl, rr, trunk);
    handleLockStatus(locked);
}

enum class SeqPhase {
    IDLE,
    WAKING,
    WAKE_WAIT,
    RUN_STEP
};

CanSequence activeSequence = CanSequence::NONE;
static SeqPhase currentPhase = SeqPhase::IDLE;

static uint8_t internal_av_seq_nibble = AV_SEQ_MIN;
static bool nag_popup_armed = false;
static bool nag_popup_pending = false;
static bool car_in_reverse = false;

enum class Aze0NagState {
    SLEEPING,
    WAITING_DELAY,
    PENDING_REVERSE,
    ACTIVE
};

static uint8_t aze0_nag_button_code = AZE0_NAG_DEFAULT_BUTTON;
static uint32_t aze0_nag_delay_ms = AZE0_NAG_DEFAULT_DELAY_MS;
static uint8_t aze0_nag_frame_count = AZE0_NAG_DEFAULT_FRAMES;
static Aze0NagState aze0_nag_state = Aze0NagState::SLEEPING;
static bool aze0_rx_seen = false;
static bool aze0_user_button_seen = false;
static unsigned long aze0_wake_time_ms = 0;
static unsigned long aze0_last_rx_ms = 0;

static bool isAVBootInitFrame(const uint8_t* data) {
    return extractBits(data, av_frame_type_field) == AV_FRAME_TYPE_SINGLE &&
           extractBits(data, av_seq_nibble_field) == AV_SEQ_BOOT_INIT;
}

static void triggerNagScreenPopup() {
    nag_popup_armed = false;
    if (car_in_reverse) {
        nag_popup_pending = true;
        return;
    }
    nag_popup_pending = false;
    handleNagScreenPopup();
}

void handleShifterMessage(const uint8_t* data, uint8_t len) {
    (void)len;
    uint8_t shifterState = static_cast<uint8_t>(extractBits(data, shifter_state_field));
    if (shifterState == SHIFTER_STATE_TRANSITION) {
        return;
    }
    if (shifterState == SHIFTER_STATE_REVERSE) {
        car_in_reverse = true;
        if (activeSequence == CanSequence::DISMISS_NAG) {
            activeSequence = CanSequence::NONE;
            currentPhase = SeqPhase::IDLE;
            nag_popup_pending = true;
        } else if (activeSequence == CanSequence::DISMISS_NAG_AZE0) {
            activeSequence = CanSequence::NONE;
            currentPhase = SeqPhase::IDLE;
            aze0_nag_state = Aze0NagState::PENDING_REVERSE;
        }
    } else if (car_in_reverse) {
        car_in_reverse = false;
        if (nag_popup_pending) {
            triggerNagScreenPopup();
        }
        if (aze0_nag_state == Aze0NagState::PENDING_REVERSE && activeSequence == CanSequence::NONE) {
            aze0_nag_state = Aze0NagState::ACTIVE;
            handleAze0NagScreenPopup();
        }
    }
}

void handleAze0PanelMessage(const uint8_t* data, uint8_t len) {
    (void)len;
    uint8_t header = static_cast<uint8_t>(extractBits(data, av_header_byte_field));
    uint8_t frameType = static_cast<uint8_t>(extractBits(data, av_frame_type_field));

    if (header == AV_KEEPALIVE_HEADER) {
        aze0_rx_seen = true;
        return;
    }

    if (frameType != AV_FRAME_TYPE_SINGLE) {
        return;
    }

    aze0_rx_seen = true;
    uint8_t seq = static_cast<uint8_t>(extractBits(data, av_seq_nibble_field));
    if (seq == AV_SEQ_BOOT_INIT) {
        internal_aze0_seq_nibble = AV_SEQ_MIN;
    } else if (seq <= AV_SEQ_MAX) {
        internal_aze0_seq_nibble = seq;
    }

    if (header == AZE0_PANEL_CMD_HEADER &&
        extractBits(data, aze0_status2_field) == AZE0_PANEL_STATUS2_BUTTON &&
        extractBits(data, aze0_button_active_field) == AZE0_PANEL_BUTTON_ACTIVE &&
        activeSequence != CanSequence::DISMISS_NAG_AZE0) {
        aze0_user_button_seen = true;
    }
}

static void updateAze0NagState(unsigned long currentTimeMs) {
    bool rxSeen = aze0_rx_seen;
    bool userBtn = aze0_user_button_seen;
    aze0_rx_seen = false;
    aze0_user_button_seen = false;

    if (rxSeen) {
        aze0_last_rx_ms = currentTimeMs;
    }

    switch (aze0_nag_state) {
        case Aze0NagState::SLEEPING:
            if (rxSeen) {
                if (userBtn) {
                    aze0_nag_state = Aze0NagState::ACTIVE;
                } else {
                    aze0_wake_time_ms = currentTimeMs;
                    aze0_nag_state = Aze0NagState::WAITING_DELAY;
                    if (aze0_nag_delay_ms == 0) {
                        if (car_in_reverse) {
                            aze0_nag_state = Aze0NagState::PENDING_REVERSE;
                        } else if (activeSequence == CanSequence::NONE) {
                            aze0_nag_state = Aze0NagState::ACTIVE;
                            handleAze0NagScreenPopup();
                        }
                    }
                }
            }
            break;

        case Aze0NagState::WAITING_DELAY:
            if (!rxSeen && (unsigned long)(currentTimeMs - aze0_last_rx_ms) >= AZE0_BUS_SLEEP_TIMEOUT_MS) {
                aze0_nag_state = Aze0NagState::SLEEPING;
            } else if (userBtn) {
                aze0_nag_state = Aze0NagState::ACTIVE;
            } else if ((unsigned long)(currentTimeMs - aze0_wake_time_ms) >= aze0_nag_delay_ms) {
                if (car_in_reverse) {
                    aze0_nag_state = Aze0NagState::PENDING_REVERSE;
                } else if (activeSequence == CanSequence::NONE) {
                    aze0_nag_state = Aze0NagState::ACTIVE;
                    handleAze0NagScreenPopup();
                }
            }
            break;

        case Aze0NagState::PENDING_REVERSE:
            if (!rxSeen && (unsigned long)(currentTimeMs - aze0_last_rx_ms) >= AZE0_BUS_SLEEP_TIMEOUT_MS) {
                aze0_nag_state = Aze0NagState::SLEEPING;
            } else if (userBtn) {
                aze0_nag_state = Aze0NagState::ACTIVE;
            } else if (!car_in_reverse && activeSequence == CanSequence::NONE) {
                aze0_nag_state = Aze0NagState::ACTIVE;
                handleAze0NagScreenPopup();
            }
            break;

        case Aze0NagState::ACTIVE:
            if (!rxSeen && (unsigned long)(currentTimeMs - aze0_last_rx_ms) >= AZE0_BUS_SLEEP_TIMEOUT_MS) {
                aze0_nag_state = Aze0NagState::SLEEPING;
            }
            break;
    }
}

void handleSteeringWheelButtonMessage(const uint8_t* data, uint8_t len) {
    (void)len;
    // Track rolling sequence counter (1..7) from single-frame 0x683 messages (ignore 0xE0 ACK and 0xF0 keep-alive)
    if (extractBits(data, av_frame_type_field) != AV_FRAME_TYPE_SINGLE) {
        return;
    }
    uint8_t seq = static_cast<uint8_t>(extractBits(data, av_seq_nibble_field));
    if (seq == AV_SEQ_BOOT_INIT) {
        internal_av_seq_nibble = AV_SEQ_MIN;
        nag_popup_armed = true;
        nag_popup_pending = false;
        car_in_reverse = false;
    } else if (seq <= AV_SEQ_MAX) {
        internal_av_seq_nibble = seq;
    }
}

void handleAVDisplayStatusMessage(const uint8_t* data, uint8_t len) {
    (void)len;
    if (isAVBootInitFrame(data)) {
        nag_popup_armed = true;
        return;
    }
    if (nag_popup_armed &&
        extractBits(data, av_header_byte_field) == AV_FIRST_FRAME_HEADER &&
        extractBits(data, av_ff_seq_byte_field) == AV_DISPLAY_NAG_READY_SEQ &&
        extractBits(data, av_ff_cmd_field) == AV_DISPLAY_STATUS_CMD) {
        triggerNagScreenPopup();
    }
}

void handleAVPopupStatusMessage(const uint8_t* data, uint8_t len) {
    (void)len;
    if (isAVBootInitFrame(data)) {
        nag_popup_armed = true;
        return;
    }
    if (nag_popup_armed &&
        extractBits(data, av_header_byte_field) == AV_FIRST_FRAME_HEADER &&
        extractBits(data, av_ff_len_byte_field) == AV_POPUP_STATUS_LEN &&
        extractBits(data, av_ff_cmd_field) == AV_DISPLAY_STATUS_CMD) {
        triggerNagScreenPopup();
    }
}

static uint8_t av_gps_payload[AV_GPS_PAYLOAD_LEN] = {0};
static uint8_t av_gps_expected_cf = 0;

void parse_av_can_gps(const uint8_t payload[AV_GPS_PAYLOAD_LEN], LeafGpsData* gps) {
    if (!payload || !gps) {
        return;
    }

    gps->lat_deg = static_cast<uint8_t>(extractBits(payload, av_gps_lat_deg_field));
    gps->lat_min = static_cast<uint8_t>(extractBits(payload, av_gps_lat_min_field));
    gps->lat_ms  = static_cast<uint16_t>(extractBits(payload, av_gps_lat_ms_field));

    gps->lon_deg = static_cast<uint8_t>(extractBits(payload, av_gps_lon_deg_field));
    gps->lon_min = static_cast<uint8_t>(extractBits(payload, av_gps_lon_min_field));
    gps->lon_ms  = static_cast<uint16_t>(extractBits(payload, av_gps_lon_ms_field));

    gps->latitude  = static_cast<double>(gps->lat_deg) +
                     (static_cast<double>(gps->lat_min) / GPS_MINUTES_PER_DEGREE) +
                     (static_cast<double>(gps->lat_ms) / GPS_MILLIARCSEC_PER_DEGREE);
    gps->longitude = static_cast<double>(gps->lon_deg) +
                     (static_cast<double>(gps->lon_min) / GPS_MINUTES_PER_DEGREE) +
                     (static_cast<double>(gps->lon_ms) / GPS_MILLIARCSEC_PER_DEGREE);
}

void handleAVGPSMessage(const uint8_t* data, uint8_t len) {
    uint8_t header = static_cast<uint8_t>(extractBits(data, av_header_byte_field));
    uint8_t frameType = static_cast<uint8_t>(extractBits(data, av_frame_type_field));

    if (header == AV_FIRST_FRAME_HEADER) {
        if (len >= AV_GPS_FF_FRAME_LEN &&
            extractBits(data, av_ff_len_byte_field) == AV_GPS_PAYLOAD_LEN &&
            extractBits(data, av_ff_msg_type_field) == AV_GPS_MSG_TYPE) {
            memcpy(av_gps_payload, &data[AV_GPS_FF_DATA_OFFSET], AV_GPS_FF_DATA_LEN);
            av_gps_expected_cf = AV_GPS_CF1_HEADER;
        } else {
            av_gps_expected_cf = 0;
        }
        return;
    }

    if (frameType == AV_FRAME_TYPE_SINGLE) {
        av_gps_expected_cf = 0;
        return;
    }

    if (frameType == AV_FRAME_TYPE_CONSECUTIVE) {
        if (header != av_gps_expected_cf) {
            av_gps_expected_cf = 0;
            return;
        }
        if (header == AV_GPS_CF1_HEADER && len >= AV_GPS_CF_FRAME_LEN) {
            memcpy(&av_gps_payload[AV_GPS_FF_DATA_LEN], &data[AV_GPS_CF_DATA_OFFSET], AV_GPS_CF_DATA_LEN);
            av_gps_expected_cf = AV_GPS_CF2_HEADER;
        } else if (header == AV_GPS_CF2_HEADER && len >= AV_GPS_CF_FRAME_LEN) {
            memcpy(&av_gps_payload[AV_GPS_FF_DATA_LEN + AV_GPS_CF_DATA_LEN], &data[AV_GPS_CF_DATA_OFFSET], AV_GPS_CF_DATA_LEN);
            av_gps_expected_cf = AV_GPS_CF3_HEADER;
        } else if (header == AV_GPS_CF3_HEADER && len >= AV_GPS_CF3_MIN_FRAME_LEN) {
            memcpy(&av_gps_payload[AV_GPS_FF_DATA_LEN + 2 * AV_GPS_CF_DATA_LEN], &data[AV_GPS_CF_DATA_OFFSET], AV_GPS_CF3_DATA_LEN);
            av_gps_expected_cf = 0;
            LeafGpsData gps{};
            parse_av_can_gps(av_gps_payload, &gps);
            handleGPSData(gps);
        } else {
            av_gps_expected_cf = 0;
        }
    }
}

void handleOdometerMessage(const uint8_t* data, uint8_t len) {
    (void)len;
    handleOdometer(static_cast<uint32_t>(extractBits(data, odometer_field)));
}

// Message parser dispatch table
static const MessageParser parsers[] = {
    CAN_PARSER(raw_soc_readout, handleSOCMessage),
    CAN_PARSER(cabin_temp_readout, handleTempMessage),
    CAN_PARSER(car_awake_readout, handleCarAwakeMessage),
    CAN_PARSER(charger_status_readout, handleChargerMessage),
    CAN_PARSER(hvac_status_readout, handleHVACMessage),
    CAN_PARSER(hvac_setpoint_readout, handleHVACSetpointMessage),
    CAN_PARSER(doors_and_locks_readout, handleDoorsAndLocksMessage),
    CAN_PARSER(odometer_readout, handleOdometerMessage),
    CAN_PARSER(shifter_status_readout, handleShifterMessage),
    CAN_PARSER(steering_wheel_button_readout, handleSteeringWheelButtonMessage),
    CAN_PARSER(av_display_status_readout, handleAVDisplayStatusMessage),
    CAN_PARSER(av_popup_status_readout, handleAVPopupStatusMessage),
    CAN_PARSER(av_gps_readout, handleAVGPSMessage),
    CAN_PARSER(aze0_panel_button_readout, handleAze0PanelMessage),
};

// Can message reception handler, to be called when a CAN message is received
void handleReceivedMessage(uint32_t identifier, uint8_t* data, uint8_t len) {
    for (const auto& p : parsers) {
        if (p.id == identifier && len >= p.expected_len) {
            p.handler(data, len);
        }
    }
}

// Sequence State Machine
extern bool carIsAwake;
static int wakeAttempts = 0;
static int stepIndex = 0;
static int repeatCount = 0;
static unsigned long nextCANEventTime = 0;

struct SequenceStep {
    uint32_t id;
    const uint8_t* data;
    uint8_t len;
    int repeats;
    int intervalMs;
    int delayAfterMs;
    SequencePayloadModifier modifier;
};

#define MSG_STEP(msg, reps, interv) { msg.identifier, msg.data, sizeof(msg.data), reps, interv, 0, nullptr }
#define MSG_DLY_STEP(msg, reps, interv, delay) { msg.identifier, msg.data, sizeof(msg.data), reps, interv, delay, nullptr }
#define MSG_MOD_STEP(msg, reps, interv, mod_fn) { msg.identifier, msg.data, sizeof(msg.data), reps, interv, 0, mod_fn }
#define WAIT_STEP(delay) { 0, nullptr, 0, 1, delay, 0, nullptr }

static uint8_t internal_hvac_setpoint_byte = 0;

void setHVACTargetTemperature(float setpoint) {
    internal_hvac_setpoint_byte = setpoint > 0.0f ? static_cast<uint8_t>(setpoint * HVAC_CMD_SETPOINT_SCALE) : 0;
}

static void hvacPayloadModifier(uint8_t* data, uint8_t len) {
    if (len > HVAC_CMD_SETPOINT_BYTE) {
        data[HVAC_CMD_SETPOINT_BYTE] = internal_hvac_setpoint_byte;
    }
}

static void avSeqPayloadModifier(uint8_t* data, uint8_t len) {
    if (len > AV_CMD_SEQ_BYTE) {
        internal_av_seq_nibble = (internal_av_seq_nibble % AV_SEQ_MAX) + AV_SEQ_MIN;
        data[AV_CMD_SEQ_BYTE] = static_cast<uint8_t>(internal_av_seq_nibble << AV_SEQ_NIBBLE_SHIFT);
    }
}

static void aze0PressPayloadModifier(uint8_t* data, uint8_t len) {
    if (len > AV_CMD_SEQ_BYTE) {
        internal_aze0_seq_nibble = (internal_aze0_seq_nibble % AV_SEQ_MAX) + AV_SEQ_MIN;
        data[AV_CMD_SEQ_BYTE] = static_cast<uint8_t>(internal_aze0_seq_nibble << AV_SEQ_NIBBLE_SHIFT);
    }
    if (len > AZE0_CMD_BUTTON_BYTE) {
        data[AZE0_CMD_BUTTON_BYTE] = aze0_nag_button_code;
    }
}

static void aze0ReleasePayloadModifier(uint8_t* data, uint8_t len) {
    if (len > AV_CMD_SEQ_BYTE) {
        internal_aze0_seq_nibble = (internal_aze0_seq_nibble % AV_SEQ_MAX) + AV_SEQ_MIN;
        data[AV_CMD_SEQ_BYTE] = static_cast<uint8_t>(internal_aze0_seq_nibble << AV_SEQ_NIBBLE_SHIFT);
    }
    if (len > AZE0_CMD_BUTTON_BYTE) {
        data[AZE0_CMD_BUTTON_BYTE] = static_cast<uint8_t>(aze0_nag_button_code & AZE0_BUTTON_RELEASE_MASK);
    }
}

static bool equalsIgnoreCase(const char* a, const char* b) {
    if (!a || !b) return false;
    while (*a && *b) {
        if (std::tolower(static_cast<unsigned char>(*a)) != std::tolower(static_cast<unsigned char>(*b))) {
            return false;
        }
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

uint8_t parseAze0NagButtonCode(const char* name) {
    if (!name || *name == '\0') {
        return 0;
    }
    if (equalsIgnoreCase(name, "status")) return AZE0_BTN_STATUS;
    if (equalsIgnoreCase(name, "map"))    return AZE0_BTN_MAP;
    if (equalsIgnoreCase(name, "fm"))     return AZE0_BTN_FM_AM;
    if (equalsIgnoreCase(name, "menu"))   return AZE0_BTN_MENU;
    if (equalsIgnoreCase(name, "ze"))     return AZE0_BTN_ZERO_EMISSION;
    if (equalsIgnoreCase(name, "cd"))     return AZE0_BTN_CD;
    if (equalsIgnoreCase(name, "aux"))    return AZE0_BTN_AUX;

    if (name[0] == '0' && (name[1] == 'x' || name[1] == 'X') &&
        std::isxdigit(static_cast<unsigned char>(name[2]))) {
        char* endPtr = nullptr;
        unsigned long parsed = std::strtoul(name + 2, &endPtr, 16);
        if (endPtr != (name + 2) && *endPtr == '\0' && parsed >= 0x80UL && parsed <= 0xFFUL) {
            return static_cast<uint8_t>(parsed);
        }
    }
    return 0;
}

static const SequenceStep seq_refresh[] = {
    MSG_DLY_STEP(hvac_init, 20, 100, 1000),
    MSG_STEP(idle_data, 20, 100)
};

static const SequenceStep seq_hvac_on[] = {
    MSG_STEP(hvac_init, 20, 100),
    MSG_MOD_STEP(hvac_on_data, 25, 100, hvacPayloadModifier),
    MSG_MOD_STEP(hvac_on_idle, 40, 100, hvacPayloadModifier),
    MSG_MOD_STEP(idle_data, 50, 100, hvacPayloadModifier)
};

static const SequenceStep seq_hvac_off[] = {
    MSG_STEP(hvac_init, 10, 100),
    MSG_STEP(interrupt_data, 9, 100),
    MSG_STEP(hvac_off_data, 8, 100),
    MSG_STEP(hvac_init, 4, 100),
    MSG_STEP(idle_data, 8, 100)
};

static const SequenceStep seq_charge_on[] = {
    MSG_STEP(start_charge_data, 20, 100),
    MSG_STEP(idle_data, 8, 100)
};

static const SequenceStep seq_unlock_doors[] = {
    MSG_STEP(unlock_doors_data, 1, 100),
    MSG_STEP(idle_data, 8, 100)
};

static const SequenceStep seq_lock_doors[] = {
    MSG_STEP(lock_doors_data, 1, 100),
    MSG_STEP(idle_data, 8, 100)
};

static const SequenceStep seq_dismiss_nag[] = {
    WAIT_STEP(1500),
    MSG_MOD_STEP(steering_wheel_button_phone_press, 1, 100, avSeqPayloadModifier),
    MSG_MOD_STEP(steering_wheel_button_phone_press, 1, 50, avSeqPayloadModifier),
    MSG_MOD_STEP(steering_wheel_button_phone_release, 1, 50, avSeqPayloadModifier)
};

static SequenceStep seq_dismiss_nag_aze0[2] = {
    MSG_MOD_STEP(aze0_panel_button_cmd, AZE0_NAG_DEFAULT_FRAMES - 1, 100, aze0PressPayloadModifier),
    MSG_MOD_STEP(aze0_panel_button_cmd, 1, 50, aze0ReleasePayloadModifier)
};

void setAze0NagConfig(uint8_t buttonCode, uint32_t delayMs, uint8_t frameCount) {
    if (buttonCode != 0) {
        aze0_nag_button_code = buttonCode;
    }
    aze0_nag_delay_ms = (delayMs > AZE0_NAG_MAX_DELAY_MS) ? AZE0_NAG_MAX_DELAY_MS : delayMs;
    if (frameCount < AZE0_NAG_MIN_FRAMES) {
        frameCount = AZE0_NAG_MIN_FRAMES;
    } else if (frameCount > AZE0_NAG_MAX_FRAMES) {
        frameCount = AZE0_NAG_MAX_FRAMES;
    }
    aze0_nag_frame_count = frameCount;
    if (frameCount == 1) {
        seq_dismiss_nag_aze0[0].repeats = 1;
        seq_dismiss_nag_aze0[0].intervalMs = 50;
    } else {
        seq_dismiss_nag_aze0[0].repeats = frameCount - 1;
        seq_dismiss_nag_aze0[0].intervalMs = 100;
    }
}

struct SequenceDef {
    CanSequence seq;
    const SequenceStep* steps;
    int length;
    bool wakeUpCar;
};

static const SequenceDef sequence_map[] = {
    { CanSequence::REFRESH, seq_refresh, sizeof(seq_refresh)/sizeof(seq_refresh[0]), true },
    { CanSequence::HVAC_ON, seq_hvac_on, sizeof(seq_hvac_on)/sizeof(seq_hvac_on[0]), true },
    { CanSequence::HVAC_OFF, seq_hvac_off, sizeof(seq_hvac_off)/sizeof(seq_hvac_off[0]), true },
    { CanSequence::CHARGE_ON, seq_charge_on, sizeof(seq_charge_on)/sizeof(seq_charge_on[0]), true },
    { CanSequence::UNLOCK_DOORS, seq_unlock_doors, sizeof(seq_unlock_doors)/sizeof(seq_unlock_doors[0]), true },
    { CanSequence::LOCK_DOORS, seq_lock_doors, sizeof(seq_lock_doors)/sizeof(seq_lock_doors[0]), true },
    { CanSequence::DISMISS_NAG, seq_dismiss_nag, sizeof(seq_dismiss_nag)/sizeof(seq_dismiss_nag[0]), false }
};

static const SequenceDef* findSequenceDef(CanSequence seq) {
    if (seq == CanSequence::DISMISS_NAG_AZE0) {
        static SequenceDef aze0_def = { CanSequence::DISMISS_NAG_AZE0, seq_dismiss_nag_aze0, 2, false };
        aze0_def.length = (aze0_nag_frame_count == 1) ? 1 : 2;
        return &aze0_def;
    }
    for (const auto& def : sequence_map) {
        if (def.seq == seq) {
            return &def;
        }
    }
    return nullptr;
}

void startSequence(CanSequence seq, unsigned long currentTimeMs) {
    if (activeSequence != CanSequence::NONE) return; // Prevent overwriting an active sequence
    const SequenceDef* def = findSequenceDef(seq);
    if (!def) return;

    resetCanLogTimestamps();
    activeSequence = seq;
    currentPhase = def->wakeUpCar ? SeqPhase::WAKING : SeqPhase::RUN_STEP;
    wakeAttempts = 0;
    stepIndex = 0;
    repeatCount = 0;
    if (def->wakeUpCar) {
        carIsAwake = false;
    }
    nextCANEventTime = currentTimeMs;
}

CanSeqResult manageCANSequence(unsigned long currentTimeMs) {
    updateAze0NagState(currentTimeMs);

    if (activeSequence == CanSequence::NONE) return CanSeqResult::IDLE;
    if ((long)(currentTimeMs - nextCANEventTime) < 0) return CanSeqResult::PROCESSING;

    switch (currentPhase) {
        case SeqPhase::WAKING:
            if (carIsAwake || wakeAttempts >= 130) {
                CanSeqResult res = carIsAwake ? CanSeqResult::WAKE_SUCCESS : CanSeqResult::WAKE_TIMEOUT;
                currentPhase = SeqPhase::WAKE_WAIT;
                nextCANEventTime = currentTimeMs + 50; 
                return res;
            } else {
                sendCAN(wakeup_data);
                wakeAttempts++;
                nextCANEventTime = currentTimeMs + 15;
            }
            break;
            
        case SeqPhase::WAKE_WAIT:
            currentPhase = SeqPhase::RUN_STEP;
            stepIndex = 0;
            repeatCount = 0;
            nextCANEventTime = currentTimeMs;
            break;
            
        case SeqPhase::RUN_STEP: {
            const SequenceDef* def = findSequenceDef(activeSequence);
            if (!def || stepIndex >= def->length) {
                activeSequence = CanSequence::NONE;
                currentPhase = SeqPhase::IDLE;
                return CanSeqResult::SEQUENCE_FINISHED;
            }

            const SequenceStep& step = def->steps[stepIndex];
            if (step.id != 0 && step.data != nullptr) {
                uint8_t buffer[8];
                uint8_t safeLen = step.len > sizeof(buffer) ? sizeof(buffer) : step.len;
                memcpy(buffer, step.data, safeLen);
                if (step.modifier) {
                    step.modifier(buffer, safeLen);
                }
                sendCAN(step.id, buffer, safeLen);
            }

            if (++repeatCount >= step.repeats) {
                stepIndex++;
                repeatCount = 0;
                const uint32_t nextDelayMs =
                    (step.delayAfterMs > step.intervalMs) ? step.delayAfterMs : step.intervalMs;
                nextCANEventTime = currentTimeMs + nextDelayMs;
            } else {
                nextCANEventTime = currentTimeMs + step.intervalMs;
            }
            break;
        }
    }
    return CanSeqResult::PROCESSING;
}
