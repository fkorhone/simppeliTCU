#include "configuration.h"
#include <Preferences.h>
#include "canLeafZE1.h"
#include "stringBuffer.h"

static Preferences preferences;
static bool nvsReady = false;

template <size_t N>
class ConfigString {
private:
    StringBuffer<N> value;
    const char* key;
    const char* default_val;
public:
    ConfigString(const char* k, const char* def) : key(k), default_val(def) {}
    
    void load() {
        if (nvsReady && preferences.isKey(key)) {
            preferences.getString(key, value.data(), value.capacity());
        } else {
            value.copyFrom(default_val);
            if (nvsReady) preferences.putString(key, value.c_str());
        }
    }
    
    ConfigStatus set(const char* val) {
        if (strlen(val) >= value.capacity()) {
            return ConfigStatus::ERROR_LENGTH;
        }
        value.copyFrom(val);
        if (nvsReady) preferences.putString(key, value.c_str());
        return ConfigStatus::OK;
    }
    
    const char* get() const { 
        return value.c_str(); 
    }
};

class ConfigInt {
private:
    int value;
    const char* key;
    int default_val;
public:
    ConfigInt(const char* k, int def) : key(k), default_val(def) {}
    
    void load() {
        if (nvsReady && preferences.isKey(key)) {
            value = preferences.getInt(key, default_val);
        } else {
            value = default_val;
            if (nvsReady) preferences.putInt(key, value);
        }
    }
    
    ConfigStatus set(int val) {
        value = val;
        if (nvsReady) preferences.putInt(key, value);
        return ConfigStatus::OK;
    }
    
    int get() const { 
        return value; 
    }
};

class ConfigBool {
private:
    bool value;
    const char* key;
    bool default_val;
public:
    ConfigBool(const char* k, bool def) : value(def), key(k), default_val(def) {}
    
    void load() {
        if (nvsReady && preferences.isKey(key)) {
            value = preferences.getBool(key, default_val);
        } else {
            value = default_val;
            if (nvsReady) preferences.putBool(key, value);
        }
    }
    
    ConfigStatus set(bool val) {
        value = val;
        if (nvsReady) preferences.putBool(key, value);
        return ConfigStatus::OK;
    }
    
    bool get() const { 
        return value; 
    }
};

// Define config objects
static ConfigString<64> conf_ssid("ssid", "");
static ConfigString<64> conf_password("password", "");
static ConfigString<64> conf_ap_ssid("ap_ssid", "");
static ConfigString<64> conf_ap_password("ap_password", "");
static ConfigString<64> conf_hostName("hostName", "leaf");
static ConfigString<64> conf_mqtt_server("mqtt_server", "");
static ConfigInt        conf_mqtt_port("mqtt_port", 8883);
static ConfigString<64> conf_mqtt_user("mqtt_user", "");
static ConfigString<64> conf_mqtt_password("mqtt_password", "");
static ConfigString<64> conf_vehicle_id("vehicle_id", "");
static ConfigBool       conf_locking_enabled("locking_enabled", false);
static ConfigBool       conf_mqtt_tls("mqtt_tls", true);
static ConfigBool       conf_hass_discovery("hass_discovery", true);
static ConfigBool       conf_nag_dismiss("nag_dismiss", true);
static ConfigString<16> conf_aze0_nag_button("aze0_nag_btn", "status");
static ConfigInt        conf_aze0_nag_delay("aze0_nag_dly", AZE0_NAG_DEFAULT_DELAY_MS);
static ConfigInt        conf_aze0_nag_frames("aze0_nag_frm", AZE0_NAG_DEFAULT_FRAMES);
static ConfigBool       conf_tracking("tracking", false);

void initConfiguration() {
    nvsReady = preferences.begin("config", false);
    if (!nvsReady) {
        Serial.println("Error: Failed to initialize NVS (Preferences). Falling back to RAM defaults.");
    }

    conf_ssid.load();
    conf_password.load();
    conf_ap_ssid.load();
    conf_ap_password.load();
    conf_hostName.load();
    conf_mqtt_server.load();
    conf_mqtt_port.load();
    conf_mqtt_user.load();
    conf_mqtt_password.load();
    conf_vehicle_id.load();
    conf_locking_enabled.load();
    conf_mqtt_tls.load();
    conf_hass_discovery.load();
    conf_nag_dismiss.load();
    conf_aze0_nag_button.load();
    conf_aze0_nag_delay.load();
    conf_aze0_nag_frames.load();
    conf_tracking.load();
}

void factoryReset() {
    if (!nvsReady) {
        Serial.println("Error: Factory reset failed because NVS is not initialized.");
        return;
    }

    if (preferences.clear()) {
        Serial.println("Factory reset completed successfully.");
    } else {
        Serial.println("Error: Factory reset failed while clearing NVS.");
    }
}

const char* getWifiSSID() { return conf_ssid.get(); }
ConfigStatus setWifiSSID(const char* value) { return conf_ssid.set(value); }

const char* getWifiPassword() { return conf_password.get(); }
ConfigStatus setWifiPassword(const char* value) { return conf_password.set(value); }

const char* getApSSID() { return conf_ap_ssid.get(); }
ConfigStatus setApSSID(const char* value) { return conf_ap_ssid.set(value); }

const char* getApPassword() { return conf_ap_password.get(); }
ConfigStatus setApPassword(const char* value) { 
    size_t len = strlen(value);
    if (len > 0 && len < 8) {
        return ConfigStatus::ERROR_PASSWORD_LENGTH;
    }
    return conf_ap_password.set(value); 
}

const char* getHostName() { return conf_hostName.get(); }
ConfigStatus setHostName(const char* value) {
    size_t len = strlen(value);
    if (len < 1 || len > 15) {
        return ConfigStatus::ERROR_HOSTNAME_LENGTH;
    }
    if (value[0] == '-' || value[len - 1] == '-') {
        return ConfigStatus::ERROR_HOSTNAME_HYPHEN;
    }
    for (size_t i = 0; i < len; i++) {
        if (!isalnum(value[i]) && value[i] != '-') {
            return ConfigStatus::ERROR_HOSTNAME_CHARS;
        }
    }
    return conf_hostName.set(value);
}

const char* getMqttServer() { return conf_mqtt_server.get(); }
ConfigStatus setMqttServer(const char* value) { return conf_mqtt_server.set(value); }

int getMqttPort() { return conf_mqtt_port.get(); }
ConfigStatus setMqttPort(int value) { return conf_mqtt_port.set(value); }

const char* getMqttUser() { return conf_mqtt_user.get(); }
ConfigStatus setMqttUser(const char* value) { return conf_mqtt_user.set(value); }

const char* getMqttPassword() { return conf_mqtt_password.get(); }
ConfigStatus setMqttPassword(const char* value) { return conf_mqtt_password.set(value); }

const char* getVehicleId() { return conf_vehicle_id.get(); }
ConfigStatus setVehicleId(const char* value) { return conf_vehicle_id.set(value); }

bool getLockingEnabled() { return conf_locking_enabled.get(); }
ConfigStatus setLockingEnabled(bool value) { return conf_locking_enabled.set(value); }

bool getMqttTls() { return conf_mqtt_tls.get(); }
ConfigStatus setMqttTls(bool value) { return conf_mqtt_tls.set(value); }

bool getHassDiscoveryEnabled() { return conf_hass_discovery.get(); }
ConfigStatus setHassDiscoveryEnabled(bool value) { return conf_hass_discovery.set(value); }

bool getNagDismissEnabled() { return conf_nag_dismiss.get(); }
ConfigStatus setNagDismissEnabled(bool value) { return conf_nag_dismiss.set(value); }

const char* getAze0NagButton() { return conf_aze0_nag_button.get(); }
ConfigStatus setAze0NagButton(const char* value) {
    if (parseAze0NagButtonCode(value) == 0) {
        return ConfigStatus::ERROR_AZE0_BUTTON;
    }
    return conf_aze0_nag_button.set(value);
}

int getAze0NagDelay() { return conf_aze0_nag_delay.get(); }
ConfigStatus setAze0NagDelay(int value) {
    if (value < 0 || static_cast<uint32_t>(value) > AZE0_NAG_MAX_DELAY_MS) {
        return ConfigStatus::ERROR_AZE0_DELAY_RANGE;
    }
    return conf_aze0_nag_delay.set(value);
}

int getAze0NagFrames() { return conf_aze0_nag_frames.get(); }
ConfigStatus setAze0NagFrames(int value) {
    if (value < AZE0_NAG_MIN_FRAMES || value > AZE0_NAG_MAX_FRAMES) {
        return ConfigStatus::ERROR_AZE0_FRAMES_RANGE;
    }
    return conf_aze0_nag_frames.set(value);
}

bool getTrackingEnabled() { return conf_tracking.get(); }
ConfigStatus setTrackingEnabled(bool value) { return conf_tracking.set(value); }
