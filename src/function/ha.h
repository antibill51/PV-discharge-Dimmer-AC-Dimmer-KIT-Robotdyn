#ifndef HA_FUNCTIONS
#define HA_FUNCTIONS

  #include <PubSubClient.h>

extern PubSubClient client;
extern Config config; // NOSONAR
extern Mqtt mqtt_config; // NOSONAR
extern System sysvar;
extern DeviceAddress addr[MAX_DALLAS];  // array of (up to) 15 temperature sensors
extern String devAddrNames[MAX_DALLAS];  // array of (up to) 15 temperature sensors
extern int deviceCount;  // nombre de sonde(s) dallas détectée(s)

const char* stringBool(bool mybool);

/// @brief déclaration des configurations HA et MQTT
struct HA
{
private: static constexpr int MQTT_INTERVAL = 60;
  /* MQTT */
private: const char* name = "none";
public: void Set_name(const char* setter) {
    name = setter ? setter : "none";
  }

private: const char* object_id = "";
public: void Set_object_id(const char* setter) {
    object_id = setter ? setter : "";
  }

private: const char* dev_cla = "";
public: void Set_dev_cla(const char* setter) {
    dev_cla = setter;
  }

private: const char* unit_of_meas = "";
public: void Set_unit_of_meas(const char* setter) {
    unit_of_meas = setter;
  }

private: const char* stat_cla = "";
public: void Set_stat_cla(const char* setter) {
    stat_cla = setter;
  }

private: const char* entity_category = "";
public: void Set_entity_category(const char* setter) {
    entity_category = setter;
  }

private: const char* entity_type = "sensor";
public: void Set_entity_type(const char* setter) {
    entity_type = setter;
  }

private: const char* icon = "";
public: void Set_icon(const char* setter) {
    icon = setter;
  }

private: const char* min = "";
public: void Set_entity_valuemin(const char* setter) {
    min = setter;
  }

private: const char* max = "";
public: void Set_entity_valuemax(const char* setter) {
    max = setter;
  }

private: const char* step = "";
public: void Set_entity_valuestep(const char* setter) {
    step = setter;
  }

private: const char* entity_option = "";
public: void Set_entity_option(const char* setter) {
    entity_option = setter;
  }

private: bool retain_flag = false;
public: void Set_retain_flag(bool setter) {
    retain_flag = setter;
  }

private: int qos = 0;
public: void Set_entity_qos(int setter) {
    qos = setter;
  }

private: bool retain = false;
public: void Set_retain(bool setter) {
    retain = setter;
  }

private: bool expire_after = false;
public: void Set_expire_after(bool setter) {
    expire_after = setter;
  }

private: String HA_sensor_type() {
    String node_id = get_node_id();
    String topic_Xlyric = String(F("Xlyric/")) + node_id + "/";
    String info;
    String dev_cla_str;
    if (strlen(dev_cla) > 0) {
      dev_cla_str = String(F("\"dev_cla\": \"")) + dev_cla + F("\",");
    }
    if (strcmp(entity_type, "sensor") == 0) {
      String unit_str;
      if (strlen(unit_of_meas) > 0) {
        unit_str = String(F("\"unit_of_meas\": \"")) + unit_of_meas + F("\",");
      }
      String stat_cla_str;
      if (strlen(stat_cla) > 0) {
        stat_cla_str = String(F("\"stat_cla\": \"")) + stat_cla + F("\",");
      }
      info = dev_cla_str +
             unit_str +
             stat_cla_str +
             F("\"value_template\": \"{{ value_json.") + object_id + F(" }}\",");
    }
    else if (strcmp(entity_type, "switch") == 0) {
      info = String(F("\"value_template\": \"{{ value_json.")) + object_id +
             F(" }}\",\"payload_on\": \"{ \\\"") + object_id +
             F("\\\" : 1 }\",\"payload_off\": \"{ \\\"") + object_id +
             F("\\\" : 0 }\",\"stat_on\": 1,\"stat_off\": 0,\"qos\": 1,\"command_topic\": \"") +
             topic_Xlyric + F("command/") + entity_type + "/" + object_id + F("\",");
    }
    else if (strcmp(entity_type, "number") == 0) {
      String unit_str;
      if (strlen(unit_of_meas) > 0) {
        unit_str = String(F("\"unit_of_meas\": \"")) + unit_of_meas + F("\",");
      }
      info = dev_cla_str +
             unit_str +
             F("\"val_tpl\": \"{{ value_json.") + object_id + F(" }}\",") +
             F("\"cmd_t\": \"") + topic_Xlyric + F("command/") + entity_type + "/" + object_id + F("\",") +
             F("\"cmd_tpl\": \"{ \\\"") + object_id + F("\\\" : {{ value }} } \",") +
             F("\"max\": \"") + max + F("\",") +
             F("\"min\": \"") + min + F("\",") +
             F("\"step\": \"") + step + F("\",");
    }
    else if (strcmp(entity_type, "select") == 0) {
      info = String(F("\"val_tpl\": \"{{ value_json.")) + object_id + F(" }}\",") +
             F("\"cmd_t\": \"") + topic_Xlyric + F("command/") + entity_type + "/" + object_id + F("\",") +
             F("\"cmd_tpl\": \"{ \\\"") + object_id + F("\\\" : \\\"{{ value }}\\\" } \",") +
             F("\"options\": [") + entity_option + F("],");
    }
    else if (strcmp(entity_type, "binary_sensor") == 0) {
      info = dev_cla_str +
             F("\"pl_on\":\"true\",\"pl_off\":\"false\",\"val_tpl\": \"{{ 'true' if (value_json.") +
             object_id + F(" | string | lower in ['true', '1']) else 'false' }}\",");
    }
    else if (strcmp(entity_type, "button") == 0) {
      info = String(F("\"cmd_t\": \"")) + topic_Xlyric + F("command/") + entity_type + "/" + object_id + F("\",") +
             F("\"pl_prs\": \"{ \\\"") + object_id + F("\\\" : 1  } \",");
    }
    return info;
  }

// setter mod_mac (no-op, get_node_mac() est dynamique)
public: void Set_node_mac(const String&) {}

public:
  String get_node_mac() const {
    String mac = WiFi.macAddress();
    if (mac.length() >= 17) {
      return mac.substring(12, 14) + mac.substring(15, 17);
    }
    return "0000";
  }

  String get_node_id() const {
    if (strlen(config.say_my_name) > 0) {
      return String(config.say_my_name);
    }
    return String("Dimmer-") + get_node_mac();
  }

  void get_node_id_buf(char* buf, size_t len) const {
    if (strlen(config.say_my_name) > 0) {
      strlcpy(buf, config.say_my_name, len);
      return;
    }
    uint8_t mac[6];
    WiFi.macAddress(mac);
    snprintf(buf, len, "Dimmer-%02X%02X", mac[4], mac[5]);
  }

    String HA_device_declare() {
      char node_id_buf[40];
      get_node_id_buf(node_id_buf, sizeof(node_id_buf));
      String IPaddress = WiFi.localIP().toString();

      char info[320];
      snprintf_P(info, sizeof(info),
        PSTR("\"dev\":{\"ids\":\"%s\",\"name\":\"%s\",\"sw\":\"Dimmer %s\",\"mdl\":\"ESP8266 %s\",\"mf\":\"Cyril Poissonnier\",\"cu\":\"http://%s\"}"),
        node_id_buf, node_id_buf, VERSION, IPaddress.c_str(), IPaddress.c_str());

      return String(info);
    }


public: void HA_unpublish(){
    if (!client.connected() || !object_id || strlen(object_id) == 0 || !entity_type || strlen(entity_type) == 0) return;
    char node_id_buf[40];
    get_node_id_buf(node_id_buf, sizeof(node_id_buf));
    char topic[128];
    snprintf_P(topic, sizeof(topic), PSTR("homeassistant/%s/%s/%s/config"), entity_type, node_id_buf, object_id);
    sysvar.wait_unlock_mqtt();
    client.publish(topic, "", true);
    client.loop();
    delay(5);
}

public: void HA_discovery(){

    // protection contre les variables non définies
    if (!name || strcmp(name, "none") == 0) { return; }

    String node_id = get_node_id();

    String icon_str = (strlen(icon) > 0) ? (String(F("\"ic\": \"")) + icon + F("\",")) : "";
    String entity_cat_str = (strlen(entity_category) > 0) ? (String(F("\"entity_category\": \"")) + entity_category + F("\",")) : "";
    String retain_str = retain ? String(F("\"ret\":true,")) : "";
    String expire_str = expire_after ? (String(F("\"exp_aft\": \"")) + String(MQTT_INTERVAL) + F("\", ")) : "";

    String topic = String(F("homeassistant/")) + entity_type + "/" + node_id + "/";
    String topic_Xlyric = String(F("Xlyric/")) + node_id + "/";

    String device = String(F("{\"name\": \"")) + name +
                    F("\",\"obj_id\": \"") + node_id + "-" + object_id +
                    F("\",\"uniq_id\": \"") + node_id + "-" + object_id +
                    F("\",\"stat_t\": \"") + topic_Xlyric + F("sensors/") + object_id + F("/state") +
                    F("\",\"avty_t\": \"") + topic_Xlyric + F("status\",")
                    + HA_sensor_type()
                    + entity_cat_str
                    + icon_str
                    + retain_str
                    + expire_str
                    + HA_device_declare() + "}";

    if (!client.connected()) {
      return;
    }
    sysvar.wait_unlock_mqtt();
    String full_topic = (object_id && strlen(object_id) != 0) ? (topic + object_id + F("/config")) : (topic + F("config"));
    if (!client.publish(full_topic.c_str(), device.c_str(), true)) {  // déclaration autoconf dimmer
      client.disconnect();
      return;
    }
    client.loop();
    delay(10);

  }

  /// @brief Supprime l'entité de Home Assistant en publiant un payload vide sur le topic discovery
  void HA_undiscover() {
    if (!config.HA || !client.connected()) {
      return;
    }
    sysvar.wait_unlock_mqtt();
    char node_id_buf[40];
    get_node_id_buf(node_id_buf, sizeof(node_id_buf));
    String topic = String(F("homeassistant/")) + entity_type + "/" + node_id_buf + "/";
    String full_topic = (object_id && strlen(object_id) != 0) ? (topic + object_id + F("/config")) : (topic + F("config"));
    client.publish(full_topic.c_str(), "", true);
    client.loop();
    delay(10);
  }

  /// @brief  senders 
  /// @param value 
  void send(const char* value) {
        if (config.JEEDOM || config.HA) {
            char node_id_buf[40];
            get_node_id_buf(node_id_buf, sizeof(node_id_buf));
            char topic[100];
            snprintf_P(topic, sizeof(topic), PSTR("Xlyric/%s/sensors/%s/state"), 
                    node_id_buf, object_id);
            
            char message[150];
            snprintf_P(message, sizeof(message), PSTR("{ \"%s\" : \"%s\" }"), 
                    object_id, value);
            
            sysvar.wait_unlock_mqtt();
            client.publish(topic, message, retain_flag);
        }
  }

  void sendInt(int value) {
      char buf[12];
      itoa(value, buf, 10);
      send(buf);
  }

  void sendFloat(float value, int decimals = 2) {
      char buf[16];
      dtostrf(value, 0, decimals, buf);
      send(buf);
  }

};

/// création des sensors
HA device_dimmer;
HA device_temp[MAX_DALLAS];  // NOSONAR
HA device_temp_master;

/// création des switchs
HA device_relay1;
HA device_relay2;
HA device_dimmer_on_off;

/// création des button
HA device_dimmer_save;

/// création number
HA device_dimmer_starting_pow;
HA device_dimmer_maxtemp;
HA device_dimmer_minpow;
HA device_dimmer_maxpow;
HA device_dimmer_send_power;

/// création select
HA device_dimmer_child_mode;
HA device_dimmer_alternate_ssr;
HA device_dimmer_start_ssr;
HA device_dimmer_reset_reason;
HA device_dimmer_free_heap;
HA device_dimmer_min_free_heap;
HA device_dimmer_uptime;
HA device_dimmer_rssi;

/// création binary_sensor
HA device_dimmer_alarm_temp;
HA device_cooler;
HA device_dimmer_alarm_temp_clear;

// creation remonté de puissance
HA device_dimmer_power;
HA device_dimmer_total_power;
HA device_dimmer_route_wh;
HA device_dimmer_force_wh;

// création du boost
HA device_dimmer_boost;
HA device_grp_route_wh[MAX_SSR_GROUPS];
HA device_grp_force_wh[MAX_SSR_GROUPS];
HA device_boost_temp;
HA device_boost_duration;
HA device_dimmer_charge1;
HA device_dimmer_charge2;
HA device_dimmer_charge3;
HA device_timer_temp_dimmer;
HA device_timer_temp_relay1;
HA device_timer_temp_relay2;
HA device_timer_cible;

void devices_init(){
  /// création des sensors
  device_dimmer.Set_name("Puissance");
  device_dimmer.Set_object_id("power");
  device_dimmer.Set_unit_of_meas("%");
  device_dimmer.Set_stat_cla("measurement");
  // fix is using native unit of measurement '%' which is not a valid unit for the device class ('power') it is using
  device_dimmer.Set_dev_cla("power_factor");
  device_dimmer.Set_icon("mdi:percent");
  device_dimmer.Set_entity_type("sensor");
  device_dimmer.Set_retain_flag(true);

  device_dimmer_power.Set_name("Watt");
  device_dimmer_power.Set_object_id("watt");
  device_dimmer_power.Set_unit_of_meas("W");
  device_dimmer_power.Set_stat_cla("measurement");
  // fix is using native unit of measurement '%' which is not a valid unit for the device class ('power') it is using
  device_dimmer_power.Set_dev_cla("power");
  device_dimmer_power.Set_icon("mdi:home-lightning-bolt-outline");
  device_dimmer_power.Set_entity_type("sensor");
  device_dimmer_power.Set_retain_flag(true);

  device_dimmer_route_wh.Set_name("Compteur routage");
  device_dimmer_route_wh.Set_object_id("route_Wh");
  device_dimmer_route_wh.Set_unit_of_meas("Wh");
  device_dimmer_route_wh.Set_stat_cla("total_increasing");
  device_dimmer_route_wh.Set_dev_cla("energy");
  device_dimmer_route_wh.Set_icon("mdi:solar-power");
  device_dimmer_route_wh.Set_entity_type("sensor");
  device_dimmer_route_wh.Set_retain_flag(true);

  device_dimmer_force_wh.Set_name("Compteur forcé");
  device_dimmer_force_wh.Set_object_id("force_Wh");
  device_dimmer_force_wh.Set_unit_of_meas("Wh");
  device_dimmer_force_wh.Set_stat_cla("total_increasing");
  device_dimmer_force_wh.Set_dev_cla("energy");
  device_dimmer_force_wh.Set_icon("mdi:lightning-bolt");
  device_dimmer_force_wh.Set_entity_type("sensor");
  device_dimmer_force_wh.Set_retain_flag(true);

  device_dimmer_total_power.Set_name("Watt total");
  device_dimmer_total_power.Set_object_id("watt_total");
  device_dimmer_total_power.Set_unit_of_meas("W");
  device_dimmer_total_power.Set_stat_cla("measurement");
  // fix is using native unit of measurement '%' which is not a valid unit for the device class ('power') it is using
  device_dimmer_total_power.Set_dev_cla("power");
  device_dimmer_total_power.Set_icon("mdi:home-lightning-bolt-outline");
  device_dimmer_total_power.Set_entity_type("sensor");
  device_dimmer_total_power.Set_retain_flag(true);

  static char ha_temp_names[MAX_DALLAS][16];
  static char ha_temp_oids[MAX_DALLAS][32];
  for (int i = 0; i < deviceCount && i < MAX_DALLAS; i++) {
    snprintf(ha_temp_names[i], sizeof(ha_temp_names[i]), "Température%d", i + 1);
    snprintf(ha_temp_oids[i], sizeof(ha_temp_oids[i]), "temperature_%s", devAddrNames[i].c_str());
    device_temp[i].Set_name(ha_temp_names[i]);
    device_temp[i].Set_object_id(ha_temp_oids[i]);
    device_temp[i].Set_unit_of_meas("°C");
    device_temp[i].Set_stat_cla("measurement");
    device_temp[i].Set_dev_cla("temperature");
    device_temp[i].Set_entity_type("sensor");
    device_temp[i].Set_entity_qos(1);
    device_temp[i].Set_retain_flag(true);
  }
  /// temp master
  device_temp_master.Set_name("Température master");
  device_temp_master.Set_object_id("temperature");
  device_temp_master.Set_unit_of_meas("°C");
  device_temp_master.Set_stat_cla("measurement");
  device_temp_master.Set_dev_cla("temperature");
  device_temp_master.Set_entity_type("sensor");
  device_temp_master.Set_entity_qos(1);
  device_temp_master.Set_retain_flag(true);

  /// création des switch
  device_relay1.Set_name("Relais 1");
  device_relay1.Set_object_id("relay1");
  device_relay1.Set_entity_type("switch");
  device_relay1.Set_retain_flag(true);

  device_relay2.Set_name("Relais 2");
  device_relay2.Set_object_id("relay2");
  device_relay2.Set_entity_type("switch");
  device_relay2.Set_retain_flag(true);

  device_dimmer_on_off.Set_name("Dimmer");
  device_dimmer_on_off.Set_object_id("on_off");
  device_dimmer_on_off.Set_entity_type("switch");
  device_dimmer_on_off.Set_retain_flag(true);



  /// création des button
  device_dimmer_save.Set_name("Sauvegarder");
  device_dimmer_save.Set_object_id("save");
  device_dimmer_save.Set_entity_type("button");
  device_dimmer_save.Set_entity_category("config");
  device_dimmer_save.Set_retain_flag(false);

  /// création des number
  device_dimmer_starting_pow.Set_name("Puissance de démarrage");
  device_dimmer_starting_pow.Set_object_id("starting_power");
  device_dimmer_starting_pow.Set_entity_type("number");
  device_dimmer_starting_pow.Set_entity_category("config");
  device_dimmer_starting_pow.Set_entity_valuemin("-100");
  device_dimmer_starting_pow.Set_entity_valuemax("500");
  device_dimmer_starting_pow.Set_entity_valuestep("1");
  device_dimmer_starting_pow.Set_retain_flag(true);

  device_dimmer_minpow.Set_name("Puissance mini");
  device_dimmer_minpow.Set_object_id("minpow");
  device_dimmer_minpow.Set_entity_type("number");
  device_dimmer_minpow.Set_entity_category("config");
  device_dimmer_minpow.Set_entity_valuemin("0");
  device_dimmer_minpow.Set_entity_valuemax("100");
  device_dimmer_minpow.Set_entity_valuestep("1");
  device_dimmer_minpow.Set_retain_flag(true);

  device_dimmer_maxpow.Set_name("Puissance maxi");
  device_dimmer_maxpow.Set_object_id("maxpow");
  device_dimmer_maxpow.Set_entity_type("number");
  device_dimmer_maxpow.Set_entity_category("config");
  device_dimmer_maxpow.Set_entity_valuemin("0");
  device_dimmer_maxpow.Set_entity_valuemax("100");
  device_dimmer_maxpow.Set_entity_valuestep("1");
  device_dimmer_maxpow.Set_retain_flag(true);

  device_dimmer_send_power.Set_name("dimmer power");
  device_dimmer_send_power.Set_object_id("powdimmer");
  device_dimmer_send_power.Set_entity_type("number");
  device_dimmer_send_power.Set_entity_category("config");
  device_dimmer_send_power.Set_entity_valuemin("0");
  device_dimmer_send_power.Set_entity_valuemax("100");
  device_dimmer_send_power.Set_entity_valuestep("1");
  device_dimmer_send_power.Set_retain_flag(true);


  /// création des select
  device_dimmer_child_mode.Set_name("Mode");
  device_dimmer_child_mode.Set_object_id("child_mode");
  device_dimmer_child_mode.Set_entity_type("select");
  device_dimmer_child_mode.Set_entity_category("config");
  device_dimmer_child_mode.Set_entity_option(R"( "off","delester","equal" )");
  device_dimmer_child_mode.Set_retain_flag(true);

  device_dimmer_alternate_ssr.Set_name("Alternance SSR");
  device_dimmer_alternate_ssr.Set_object_id("alternate_ssr");
  device_dimmer_alternate_ssr.Set_entity_type("select");
  device_dimmer_alternate_ssr.Set_entity_category("config");
  device_dimmer_alternate_ssr.Set_entity_option(R"( "off","quotidien","hebdomadaire" )");
  device_dimmer_alternate_ssr.Set_retain_flag(true);

  device_dimmer_start_ssr.Set_name("SSR de démarrage");
  device_dimmer_start_ssr.Set_object_id("start_ssr");
  device_dimmer_start_ssr.Set_entity_type("sensor");
  device_dimmer_start_ssr.Set_entity_category("diagnostic");
  device_dimmer_start_ssr.Set_stat_cla("measurement");
  device_dimmer_start_ssr.Set_retain_flag(true);

  device_dimmer_reset_reason.Set_name("Raison du reboot");
  device_dimmer_reset_reason.Set_object_id("reset_reason");
  device_dimmer_reset_reason.Set_entity_type("sensor");
  device_dimmer_reset_reason.Set_entity_category("diagnostic");
  device_dimmer_reset_reason.Set_icon("mdi:restart-alert");
  device_dimmer_reset_reason.Set_retain_flag(true);

  device_dimmer_free_heap.Set_name("Mémoire libre");
  device_dimmer_free_heap.Set_object_id("free_heap");
  device_dimmer_free_heap.Set_entity_type("sensor");
  device_dimmer_free_heap.Set_entity_category("diagnostic");
  device_dimmer_free_heap.Set_unit_of_meas("B");
  device_dimmer_free_heap.Set_stat_cla("measurement");
  device_dimmer_free_heap.Set_icon("mdi:memory");
  device_dimmer_free_heap.Set_retain_flag(true);

  device_dimmer_min_free_heap.Set_name("Mémoire libre mini");
  device_dimmer_min_free_heap.Set_object_id("min_free_heap");
  device_dimmer_min_free_heap.Set_entity_type("sensor");
  device_dimmer_min_free_heap.Set_entity_category("diagnostic");
  device_dimmer_min_free_heap.Set_unit_of_meas("B");
  device_dimmer_min_free_heap.Set_stat_cla("measurement");
  device_dimmer_min_free_heap.Set_icon("mdi:memory");
  device_dimmer_min_free_heap.Set_retain_flag(true);

  device_dimmer_uptime.Set_name("Uptime");
  device_dimmer_uptime.Set_object_id("uptime");
  device_dimmer_uptime.Set_entity_type("sensor");
  device_dimmer_uptime.Set_entity_category("diagnostic");
  device_dimmer_uptime.Set_unit_of_meas("s");
  device_dimmer_uptime.Set_dev_cla("duration");
  device_dimmer_uptime.Set_stat_cla("total_increasing");
  device_dimmer_uptime.Set_retain_flag(true);

  device_dimmer_rssi.Set_name("WiFi RSSI");
  device_dimmer_rssi.Set_object_id("rssi");
  device_dimmer_rssi.Set_entity_type("sensor");
  device_dimmer_rssi.Set_entity_category("diagnostic");
  device_dimmer_rssi.Set_unit_of_meas("dBm");
  device_dimmer_rssi.Set_dev_cla("signal_strength");
  device_dimmer_rssi.Set_stat_cla("measurement");
  device_dimmer_rssi.Set_retain_flag(true);

  // création des binary_sensor
  device_dimmer_alarm_temp.Set_name("Surchauffe");
  device_dimmer_alarm_temp.Set_object_id("alarm_temp");
  device_dimmer_alarm_temp.Set_entity_type("binary_sensor");
  device_dimmer_alarm_temp.Set_entity_category("diagnostic");
  device_dimmer_alarm_temp.Set_dev_cla("problem");
  device_dimmer_alarm_temp.Set_retain_flag(true);

  device_cooler.Set_name("Ventilateur");
  device_cooler.Set_object_id("cooler");
  device_cooler.Set_entity_type("binary_sensor");
  device_cooler.Set_entity_category("diagnostic");
  device_cooler.Set_dev_cla("running");
  device_cooler.Set_retain_flag(true);

  device_dimmer_alarm_temp_clear.Set_name("Reset alarme");
  device_dimmer_alarm_temp_clear.Set_object_id("reset_alarm");
  device_dimmer_alarm_temp_clear.Set_entity_type("button");
  device_dimmer_alarm_temp_clear.Set_entity_category("config");
  device_dimmer_alarm_temp_clear.Set_entity_qos(0);
  device_dimmer_alarm_temp_clear.Set_retain_flag(false);

  device_dimmer_boost.Set_name("BOOST Température");
  device_dimmer_boost.Set_object_id("boost");
  device_dimmer_boost.Set_entity_type("switch");
  device_dimmer_boost.Set_retain_flag(true);

  // entités BOOST supplémentaires
  device_boost_temp.Set_name("BOOST Température");
  device_boost_temp.Set_object_id("boost_temp");
  device_boost_temp.Set_entity_type("number");
  device_boost_temp.Set_entity_category("config");
  device_boost_temp.Set_entity_valuemin("0");
  device_boost_temp.Set_entity_valuemax("88");
  device_boost_temp.Set_entity_valuestep("1");
  device_boost_temp.Set_unit_of_meas("°C");
  device_boost_temp.Set_dev_cla("temperature");
  device_boost_temp.Set_retain_flag(true);

  device_boost_duration.Set_name("BOOST Durée");
  device_boost_duration.Set_object_id("boost_duration");
  device_boost_duration.Set_entity_type("number");
  device_boost_duration.Set_entity_category("config");
  device_boost_duration.Set_entity_valuemin("0");
  device_boost_duration.Set_entity_valuemax("240");
  device_boost_duration.Set_entity_valuestep("5");
  device_boost_duration.Set_unit_of_meas("min");
  device_boost_duration.Set_dev_cla("duration");
  device_boost_duration.Set_retain_flag(true);

  device_dimmer_charge1.Set_name("Charge 1");
  device_dimmer_charge1.Set_object_id("charge1");
  device_dimmer_charge1.Set_entity_type("number");
  device_dimmer_charge1.Set_entity_category("config");
  device_dimmer_charge1.Set_entity_valuemin("0");
  device_dimmer_charge1.Set_entity_valuemax("6000");
  device_dimmer_charge1.Set_entity_valuestep("10");
  device_dimmer_charge1.Set_unit_of_meas("W");
  device_dimmer_charge1.Set_dev_cla("power");
  device_dimmer_charge1.Set_retain_flag(true);

  device_dimmer_charge2.Set_name("Charge 2");
  device_dimmer_charge2.Set_object_id("charge2");
  device_dimmer_charge2.Set_entity_type("number");
  device_dimmer_charge2.Set_entity_category("config");
  device_dimmer_charge2.Set_entity_valuemin("0");
  device_dimmer_charge2.Set_entity_valuemax("6000");
  device_dimmer_charge2.Set_entity_valuestep("10");
  device_dimmer_charge2.Set_unit_of_meas("W");
  device_dimmer_charge2.Set_dev_cla("power");
  device_dimmer_charge2.Set_retain_flag(true);

  device_dimmer_charge3.Set_name("Charge 3");
  device_dimmer_charge3.Set_object_id("charge3");
  device_dimmer_charge3.Set_entity_type("number");
  device_dimmer_charge3.Set_entity_category("config");
  device_dimmer_charge3.Set_entity_valuemin("0");
  device_dimmer_charge3.Set_entity_valuemax("6000");
  device_dimmer_charge3.Set_entity_valuestep("10");
  device_dimmer_charge3.Set_unit_of_meas("W");
  device_dimmer_charge3.Set_dev_cla("power");
  device_dimmer_charge3.Set_retain_flag(true);

  device_dimmer_maxtemp.Set_name("Température maxi");
  device_dimmer_maxtemp.Set_object_id("maxtemp");
  device_dimmer_maxtemp.Set_entity_type("number");
  device_dimmer_maxtemp.Set_entity_category("config");
  device_dimmer_maxtemp.Set_entity_valuemin("0");
  device_dimmer_maxtemp.Set_entity_valuemax("88");
  device_dimmer_maxtemp.Set_entity_valuestep("1");
  device_dimmer_maxtemp.Set_unit_of_meas("°C");
  device_dimmer_maxtemp.Set_dev_cla("temperature");
  device_dimmer_maxtemp.Set_retain_flag(true);

  device_timer_temp_dimmer.Set_name("Consigne température Dimmer");
  device_timer_temp_dimmer.Set_object_id("timer_temp_dimmer");
  device_timer_temp_dimmer.Set_entity_type("number");
  device_timer_temp_dimmer.Set_entity_category("config");
  device_timer_temp_dimmer.Set_entity_valuemin("0");
  device_timer_temp_dimmer.Set_entity_valuemax("88");
  device_timer_temp_dimmer.Set_entity_valuestep("1");
  device_timer_temp_dimmer.Set_unit_of_meas("°C");
  device_timer_temp_dimmer.Set_dev_cla("temperature");
  device_timer_temp_dimmer.Set_retain_flag(true);

  device_timer_temp_relay1.Set_name("Consigne température Relay1");
  device_timer_temp_relay1.Set_object_id("timer_temp_relay1");
  device_timer_temp_relay1.Set_entity_type("number");
  device_timer_temp_relay1.Set_entity_category("config");
  device_timer_temp_relay1.Set_entity_valuemin("0");
  device_timer_temp_relay1.Set_entity_valuemax("88");
  device_timer_temp_relay1.Set_entity_valuestep("1");
  device_timer_temp_relay1.Set_unit_of_meas("°C");
  device_timer_temp_relay1.Set_dev_cla("temperature");
  device_timer_temp_relay1.Set_retain_flag(true);

  device_timer_temp_relay2.Set_name("Consigne température Relay2");
  device_timer_temp_relay2.Set_object_id("timer_temp_relay2");
  device_timer_temp_relay2.Set_entity_type("number");
  device_timer_temp_relay2.Set_entity_category("config");
  device_timer_temp_relay2.Set_entity_valuemin("0");
  device_timer_temp_relay2.Set_entity_valuemax("88");
  device_timer_temp_relay2.Set_entity_valuestep("1");
  device_timer_temp_relay2.Set_unit_of_meas("°C");
  device_timer_temp_relay2.Set_dev_cla("temperature");
  device_timer_temp_relay2.Set_retain_flag(true);

  device_timer_cible.Set_name("Heure démarrage cible");
  device_timer_cible.Set_object_id("timer_heure_cible");
  device_timer_cible.Set_entity_type("sensor");
  device_timer_cible.Set_retain_flag(true);

}

void HA_discover(){
  if (config.HA) {

    Serial.println("HA discovery" );
    /// création des binary_sensor et enregistrement sous HA
    device_dimmer_on_off.HA_discovery();
    device_dimmer_on_off.sendInt(config.dimmer_on_off);

    device_dimmer.HA_discovery();
    device_dimmer.sendFloat(sysvar.puissance);

    device_dimmer_power.HA_discovery();
    device_dimmer_power.sendInt(sysvar.puissance * config.charge / 100);

    device_dimmer_route_wh.HA_discovery();

    device_dimmer_force_wh.HA_discovery();

    device_dimmer_total_power.HA_discovery();
    device_dimmer_total_power.sendInt(sysvar.puissance_cumul + (sysvar.puissance * config.charge / 100));

    device_cooler.HA_discovery();
    device_cooler.send(stringBool(false));

    device_temp_master.HA_discovery();  // discovery fait à la 1ere réception sonde ou mqtt.

    #ifdef RELAY1
    device_relay1.HA_discovery();
    device_relay1.sendInt(0);
    #endif
    #ifdef RELAY2
    device_relay2.HA_discovery();
    device_relay2.sendInt(0);
    #endif

    // boost
  uint8_t groups_mask = 0;
  for (uint8_t i = 0; i < config.num_groups && i < MAX_SSR_GROUPS; i++) {
    if (config.groups[i].active) groups_mask |= config.groups[i].ssr_mask;
  }
  uint8_t active_ssr_mask = (config.charge1 > 0 ? 1 : 0) | (config.charge2 > 0 ? 2 : 0) | (config.charge3 > 0 ? 4 : 0);
  bool show_classic_boost = (config.num_groups == 0) || ((active_ssr_mask & ~groups_mask) != 0);

  if (show_classic_boost) {
    device_dimmer_boost.HA_discovery();
  } else {
    device_dimmer_boost.HA_unpublish();
  }

  static char ha_grp_route_names[MAX_SSR_GROUPS][36];
  static char ha_grp_force_names[MAX_SSR_GROUPS][36];
  static const char* const ha_grp_route_oids[MAX_SSR_GROUPS] = {"route_wh_g1", "route_wh_g2", "route_wh_g3"};
  static const char* const ha_grp_force_oids[MAX_SSR_GROUPS] = {"force_wh_g1", "force_wh_g2", "force_wh_g3"};
  for (uint8_t g = 0; g < MAX_SSR_GROUPS; g++) {
    char id_buf[24];
    char name_buf[40];
    bool active_g = (g < config.num_groups && config.groups[g].active);
    const char* gname = active_g ? config.groups[g].name : "Groupe";

    HA tmp_boost;
    snprintf(id_buf, sizeof(id_buf), "boost_g%u", g + 1);
    snprintf(name_buf, sizeof(name_buf), "BOOST %s", gname);
    tmp_boost.Set_name(name_buf);
    tmp_boost.Set_object_id(id_buf);
    tmp_boost.Set_entity_type("switch");
    tmp_boost.Set_retain_flag(true);

    snprintf(ha_grp_route_names[g], sizeof(ha_grp_route_names[g]), "Routage %s", gname);
    device_grp_route_wh[g].Set_name(ha_grp_route_names[g]);
    device_grp_route_wh[g].Set_object_id(ha_grp_route_oids[g]);
    device_grp_route_wh[g].Set_unit_of_meas("Wh");
    device_grp_route_wh[g].Set_stat_cla("total_increasing");
    device_grp_route_wh[g].Set_dev_cla("energy");
    device_grp_route_wh[g].Set_icon("mdi:solar-power");
    device_grp_route_wh[g].Set_entity_type("sensor");
    device_grp_route_wh[g].Set_retain_flag(true);

    snprintf(ha_grp_force_names[g], sizeof(ha_grp_force_names[g]), "Forcé %s", gname);
    device_grp_force_wh[g].Set_name(ha_grp_force_names[g]);
    device_grp_force_wh[g].Set_object_id(ha_grp_force_oids[g]);
    device_grp_force_wh[g].Set_unit_of_meas("Wh");
    device_grp_force_wh[g].Set_stat_cla("total_increasing");
    device_grp_force_wh[g].Set_dev_cla("energy");
    device_grp_force_wh[g].Set_icon("mdi:lightning-bolt");
    device_grp_force_wh[g].Set_entity_type("sensor");
    device_grp_force_wh[g].Set_retain_flag(true);

    if (active_g) {
      tmp_boost.HA_discovery();
      tmp_boost.sendInt(0);
      device_grp_route_wh[g].HA_discovery();
      device_grp_force_wh[g].HA_discovery();
    } else {
      tmp_boost.HA_unpublish();
      device_grp_route_wh[g].HA_unpublish();
      device_grp_force_wh[g].HA_unpublish();
    }
  }

    // entités BOOST supplémentaires
    device_boost_temp.HA_discovery();
    device_boost_duration.HA_discovery();
    device_boost_duration.sendInt(0);

    device_timer_temp_dimmer.HA_discovery();
    device_timer_temp_relay1.HA_discovery();
    device_timer_temp_relay2.HA_discovery();
    device_timer_cible.HA_discovery();

    device_dimmer_starting_pow.HA_discovery();
    device_dimmer_starting_pow.sendInt(config.startingpow);

    device_dimmer_minpow.HA_discovery();
    device_dimmer_minpow.sendInt(config.minpow);

    device_dimmer_maxpow.HA_discovery();
    device_dimmer_maxpow.sendInt(config.maxpow);

    device_dimmer_maxtemp.HA_discovery();
    Serial.printf("DEBUG: Sending maxtemp: %d\n", config.maxtemp);
    device_dimmer_maxtemp.sendInt(config.maxtemp);

    device_dimmer_charge1.HA_discovery();
    device_dimmer_charge1.sendInt(config.charge1);

    device_dimmer_charge2.HA_discovery();
    device_dimmer_charge2.sendInt(config.charge2);

    device_dimmer_charge3.HA_discovery();
    device_dimmer_charge3.sendInt(config.charge3);

    device_dimmer_send_power.HA_discovery();
    device_dimmer_send_power.sendInt(sysvar.puissance);

    device_dimmer_child_mode.HA_discovery();
    device_dimmer_child_mode.send(config.mode);

    device_dimmer_alternate_ssr.HA_discovery();
    device_dimmer_alternate_ssr.send(config.alternate_ssr == 1 ? "quotidien" : (config.alternate_ssr == 2 ? "hebdomadaire" : "off"));

    device_dimmer_start_ssr.HA_discovery();
    device_dimmer_start_ssr.sendInt(config.get_start_ssr());

    if (config.HA_diag) {
      device_dimmer_reset_reason.HA_discovery();
      device_dimmer_reset_reason.send(sysvar.reset_reason_str);

      device_dimmer_free_heap.HA_discovery();
      device_dimmer_free_heap.sendInt((int)ESP.getFreeHeap());

      device_dimmer_min_free_heap.HA_discovery();
      #if defined(ESP32) || defined(ESP32ETH)
      device_dimmer_min_free_heap.sendInt((int)ESP.getMinFreeHeap());
      #else
      device_dimmer_min_free_heap.sendInt((int)ESP.getMaxFreeBlockSize());
      #endif

      device_dimmer_uptime.HA_discovery();
      device_dimmer_uptime.sendInt((int)(millis() / 1000));

      device_dimmer_rssi.HA_discovery();
      device_dimmer_rssi.sendInt(WiFi.RSSI());
    } else {
      device_dimmer_reset_reason.HA_undiscover();
      device_dimmer_free_heap.HA_undiscover();
      device_dimmer_min_free_heap.HA_undiscover();
      device_dimmer_uptime.HA_undiscover();
      device_dimmer_rssi.HA_undiscover();
    }

    device_dimmer_save.HA_discovery();

    for (int g = 0; g < MAX_SSR_GROUPS; g++) {
      char gid[16];
      snprintf(gid, sizeof(gid), "group_%d", g + 1);
      char oid[32];
      char nbuf[48];
      const char* gname = (g < config.num_groups && strlen(config.groups[g].name) > 0) ? config.groups[g].name : "Groupe";

      if (g < config.num_groups && config.groups[g].active) {
        {
          HA tmp;
          snprintf(nbuf, sizeof(nbuf), "%s Température", gname);
          snprintf(oid, sizeof(oid), "%s_temp", gid);
          tmp.Set_name(nbuf); tmp.Set_object_id(oid); tmp.Set_dev_cla("temperature");
          tmp.Set_unit_of_meas("°C"); tmp.Set_stat_cla("measurement"); tmp.Set_retain_flag(true);
          tmp.HA_discovery();
        }
        {
          HA tmp;
          snprintf(nbuf, sizeof(nbuf), "%s Puissance", gname);
          snprintf(oid, sizeof(oid), "%s_power", gid);
          tmp.Set_name(nbuf); tmp.Set_object_id(oid); tmp.Set_dev_cla("power");
          tmp.Set_unit_of_meas("W"); tmp.Set_stat_cla("measurement"); tmp.Set_retain_flag(true);
          tmp.HA_discovery(); tmp.sendInt(0);
        }
        {
          HA tmp;
          snprintf(nbuf, sizeof(nbuf), "%s Routage Wh", gname);
          snprintf(oid, sizeof(oid), "%s_route_wh", gid);
          tmp.Set_name(nbuf); tmp.Set_object_id(oid); tmp.Set_dev_cla("energy");
          tmp.Set_unit_of_meas("Wh"); tmp.Set_stat_cla("total_increasing"); tmp.Set_retain_flag(true);
          tmp.HA_discovery(); tmp.sendInt(0);
        }
        {
          HA tmp;
          snprintf(nbuf, sizeof(nbuf), "%s Forcé Wh", gname);
          snprintf(oid, sizeof(oid), "%s_force_wh", gid);
          tmp.Set_name(nbuf); tmp.Set_object_id(oid); tmp.Set_dev_cla("energy");
          tmp.Set_unit_of_meas("Wh"); tmp.Set_stat_cla("total_increasing"); tmp.Set_retain_flag(true);
          tmp.HA_discovery(); tmp.sendInt(0);
        }
        {
          HA tmp;
          snprintf(nbuf, sizeof(nbuf), "%s Boost", gname);
          snprintf(oid, sizeof(oid), "%s_boost", gid);
          tmp.Set_name(nbuf); tmp.Set_object_id(oid); tmp.Set_entity_type("switch"); tmp.Set_retain_flag(true);
          tmp.HA_discovery(); tmp.sendInt(0);
        }
      } else {
        const char* suffixes[] = {"_temp", "_power", "_route_wh", "_force_wh", "_boost"};
        const char* types[]    = {"sensor", "sensor", "sensor", "sensor", "switch"};
        for (int k = 0; k < 5; k++) {
          HA tmp;
          snprintf(oid, sizeof(oid), "%s%s", gid, suffixes[k]);
          tmp.Set_object_id(oid);
          tmp.Set_entity_type(types[k]);
          tmp.HA_unpublish();
        }
      }
    }
  }
}
#endif