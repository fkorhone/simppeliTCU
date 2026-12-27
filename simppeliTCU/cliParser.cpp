#include "cliParser.h"
#include <Arduino.h>
#include "canLeafZE1.h"
#include "configuration.h"
#include "version.h"

static char inputBuffer[128];
static int inputIndex = 0;

// Parses a boolean CLI value ("true"/"1"/"false"/"0") and applies it via the given setter.
// Prints an error and returns false if the value is not a valid boolean.
static bool applyBoolParam(const char* val, ConfigStatus (*setter)(bool), ConfigStatus& status) {
    bool b;
    if (strcmp(val, "true") == 0 || strcmp(val, "1") == 0) {
        b = true;
    } else if (strcmp(val, "false") == 0 || strcmp(val, "0") == 0) {
        b = false;
    } else {
        Serial.println("Error: Value must be 'true', 'false', '1', or '0'.");
        return false;
    }
    status = setter(b);
    return true;
}

// Parses a strict base-10 integer string. Returns false on empty or trailing junk.
static bool parseStrictInt(const char* val, int& out) {
    if (!val || *val == '\0') return false;
    char* endPtr = nullptr;
    long parsed = strtol(val, &endPtr, 10);
    if (endPtr == val || *endPtr != '\0') return false;
    out = static_cast<int>(parsed);
    return true;
}

static void syncAze0NagConfig() {
    setAze0NagConfig(
        parseAze0NagButtonCode(getAze0NagButton()),
        static_cast<uint32_t>(getAze0NagDelay()),
        static_cast<uint8_t>(getAze0NagFrames())
    );
}

void executeCommand(char* cmd) {
    char* command = strtok(cmd, " ");
    if (command == NULL) return;

    if (strcmp(command, "list") == 0) {
        char* option = strtok(NULL, " ");
        bool showSecrets = (option != NULL && strcmp(option, "--secrets") == 0);

        Serial.println("Current Configuration:");
        Serial.printf("  version: %s\n", FW_FULL_VERSION);
        Serial.printf("  ssid: %s\n", getWifiSSID());
        Serial.printf("  password: %s\n", showSecrets ? getWifiPassword() : "****");
        Serial.printf("  ap_ssid: %s\n", getApSSID());
        Serial.printf("  ap_password: %s\n", showSecrets ? getApPassword() : "****");
        Serial.printf("  hostName: %s\n", getHostName());
        Serial.printf("  mqtt_server: %s\n", getMqttServer());
        Serial.printf("  mqtt_port: %d\n", getMqttPort());
        Serial.printf("  mqtt_user: %s\n", getMqttUser());
        Serial.printf("  mqtt_password: %s\n", showSecrets ? getMqttPassword() : "****");
        Serial.printf("  vehicle_id: %s\n", getVehicleId());
        Serial.printf("  locking_enabled: %s\n", getLockingEnabled() ? "true" : "false");
        Serial.printf("  mqtt_tls: %s\n", getMqttTls() ? "true" : "false");
        Serial.printf("  hass_discovery: %s\n", getHassDiscoveryEnabled() ? "true" : "false");
        Serial.printf("  nag_dismiss: %s\n", getNagDismissEnabled() ? "true" : "false");
        Serial.printf("  aze0_nag_button: %s\n", getAze0NagButton());
        Serial.printf("  aze0_nag_delay: %d\n", getAze0NagDelay());
        Serial.printf("  aze0_nag_frames: %d\n", getAze0NagFrames());
        Serial.printf("  tracking: %s\n", getTrackingEnabled() ? "true" : "false");
        if (!showSecrets) {
            Serial.println("  (use 'list --secrets' to display secret values)");
        }
    } 
    else if (strcmp(command, "get") == 0) {
        char* key = strtok(NULL, " ");
        if (key != NULL) {
            if (strcmp(key, "version") == 0) Serial.println(FW_FULL_VERSION);
            else if (strcmp(key, "ssid") == 0) Serial.println(getWifiSSID());
            else if (strcmp(key, "password") == 0) Serial.println("****");
            else if (strcmp(key, "ap_ssid") == 0) Serial.println(getApSSID());
            else if (strcmp(key, "ap_password") == 0) Serial.println("****");
            else if (strcmp(key, "hostName") == 0) Serial.println(getHostName());
            else if (strcmp(key, "mqtt_server") == 0) Serial.println(getMqttServer());
            else if (strcmp(key, "mqtt_port") == 0) Serial.println(getMqttPort());
            else if (strcmp(key, "mqtt_user") == 0) Serial.println(getMqttUser());
            else if (strcmp(key, "mqtt_password") == 0) Serial.println("****");
            else if (strcmp(key, "vehicle_id") == 0) Serial.println(getVehicleId());
            else if (strcmp(key, "locking_enabled") == 0) Serial.println(getLockingEnabled() ? "true" : "false");
            else if (strcmp(key, "mqtt_tls") == 0) Serial.println(getMqttTls() ? "true" : "false");
            else if (strcmp(key, "hass_discovery") == 0) Serial.println(getHassDiscoveryEnabled() ? "true" : "false");
            else if (strcmp(key, "nag_dismiss") == 0) Serial.println(getNagDismissEnabled() ? "true" : "false");
            else if (strcmp(key, "aze0_nag_button") == 0) Serial.println(getAze0NagButton());
            else if (strcmp(key, "aze0_nag_delay") == 0) Serial.println(getAze0NagDelay());
            else if (strcmp(key, "aze0_nag_frames") == 0) Serial.println(getAze0NagFrames());
            else if (strcmp(key, "tracking") == 0) Serial.println(getTrackingEnabled() ? "true" : "false");
            else Serial.println("Unknown parameter.");
        } else {
            Serial.println("Usage: get <key>");
        }
    } 
    else if (strcmp(command, "set") == 0) {
        char* key = strtok(NULL, " ");
        if (key != NULL) {
            char* val = strtok(NULL, ""); // Get rest of the string
            if (val == NULL) val = (char*)""; // Allow empty values

            ConfigStatus status = ConfigStatus::ERROR_UNKNOWN;

            if (strcmp(key, "ssid") == 0) status = setWifiSSID(val);
            else if (strcmp(key, "password") == 0) status = setWifiPassword(val);
            else if (strcmp(key, "ap_ssid") == 0) status = setApSSID(val);
            else if (strcmp(key, "ap_password") == 0) status = setApPassword(val);
            else if (strcmp(key, "hostName") == 0) status = setHostName(val);
            else if (strcmp(key, "mqtt_server") == 0) status = setMqttServer(val);
            else if (strcmp(key, "mqtt_port") == 0) {
                int port = atoi(val);
                if (port > 0 && port <= 65535) {
                    status = setMqttPort(port);
                } else {
                    status = ConfigStatus::ERROR_PORT_RANGE;
                }
            }
            else if (strcmp(key, "mqtt_user") == 0) status = setMqttUser(val);
            else if (strcmp(key, "mqtt_password") == 0) status = setMqttPassword(val);
            else if (strcmp(key, "vehicle_id") == 0) status = setVehicleId(val);
            else if (strcmp(key, "locking_enabled") == 0) { if (!applyBoolParam(val, setLockingEnabled, status)) return; }
            else if (strcmp(key, "mqtt_tls") == 0) { if (!applyBoolParam(val, setMqttTls, status)) return; }
            else if (strcmp(key, "hass_discovery") == 0) { if (!applyBoolParam(val, setHassDiscoveryEnabled, status)) return; }
            else if (strcmp(key, "nag_dismiss") == 0) { if (!applyBoolParam(val, setNagDismissEnabled, status)) return; }
            else if (strcmp(key, "aze0_nag_button") == 0) {
                status = setAze0NagButton(val);
                if (status == ConfigStatus::OK) syncAze0NagConfig();
            }
            else if (strcmp(key, "aze0_nag_delay") == 0) {
                int delayMs = 0;
                status = parseStrictInt(val, delayMs) ? setAze0NagDelay(delayMs) : ConfigStatus::ERROR_AZE0_DELAY_RANGE;
                if (status == ConfigStatus::OK) syncAze0NagConfig();
            }
            else if (strcmp(key, "aze0_nag_frames") == 0) {
                int frames = 0;
                status = parseStrictInt(val, frames) ? setAze0NagFrames(frames) : ConfigStatus::ERROR_AZE0_FRAMES_RANGE;
                if (status == ConfigStatus::OK) syncAze0NagConfig();
            }
            else if (strcmp(key, "tracking") == 0) { if (!applyBoolParam(val, setTrackingEnabled, status)) return; }
            else {
                Serial.println("Unknown parameter.");
                return;
            }
            
            if (status == ConfigStatus::OK) {
                Serial.println("Value updated.");
            } else if (status == ConfigStatus::ERROR_LENGTH) {
                Serial.println("Error: Value exceeds maximum allowed length.");
            } else if (status == ConfigStatus::ERROR_PASSWORD_LENGTH) {
                Serial.println("Error: AP Password must be either empty or at least 8 characters long.");
            } else if (status == ConfigStatus::ERROR_HOSTNAME_LENGTH) {
                Serial.println("Error: Hostname must be 1-15 characters long.");
            } else if (status == ConfigStatus::ERROR_HOSTNAME_HYPHEN) {
                Serial.println("Error: Hostname cannot start or end with a hyphen.");
            } else if (status == ConfigStatus::ERROR_HOSTNAME_CHARS) {
                Serial.println("Error: Hostname can only contain letters, numbers, and hyphens.");
            } else if (status == ConfigStatus::ERROR_PORT_RANGE) {
                Serial.println("Error: Invalid port number. Must be 1-65535. Value not updated.");
            } else if (status == ConfigStatus::ERROR_AZE0_BUTTON) {
                Serial.println("Error: Invalid button. Use status, map, fm, menu, ze, cd, aux, or hex 0x80-0xFF.");
            } else if (status == ConfigStatus::ERROR_AZE0_DELAY_RANGE) {
                Serial.println("Error: Invalid delay. Must be 0-60000 ms.");
            } else if (status == ConfigStatus::ERROR_AZE0_FRAMES_RANGE) {
                Serial.println("Error: Invalid frame count. Must be 1-5.");
            } else {
                Serial.println("Error: Failed to update value.");
            }
        } else {
            Serial.println("Usage: set <key> <value>");
        }
    } 
    else if (strcmp(command, "version") == 0) {
        Serial.println(FW_FULL_VERSION);
    }
    else if (strcmp(command, "reboot") == 0) {
        Serial.println("Rebooting...");
        delay(100);
        ESP.restart();
    } 
    else if (strcmp(command, "factory-reset") == 0) {
        Serial.println("Performing factory reset...");
        factoryReset();
        delay(100);
        ESP.restart();
    }
    else {
        Serial.println("Unknown command.");
    }
}

void processSerialInput() {
    while (Serial.available() > 0) {
        char c = Serial.read();
        
        if (c == '\n' || c == '\r') {
            if (inputIndex > 0) {
                inputBuffer[inputIndex] = '\0';
                executeCommand(inputBuffer);
                inputIndex = 0;
            }
        } 
        else if (inputIndex < (sizeof(inputBuffer) - 1)) {
            inputBuffer[inputIndex++] = c;
        }
    }
}