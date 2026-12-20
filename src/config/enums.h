#ifndef ENUMS
#define ENUMS

#include <Arduino.h>

#if defined(ESP32) || defined(ESP32ETH)
  #include "WiFi.h"
#else
  #include <ESP8266WiFi.h>
#endif

#if defined(ESP32) || defined(ESP32ETH)
  #include <FS.h>
  #include "SPIFFS.h"
  #define LittleFS SPIFFS // Fonctionne, mais est-ce correct?
#else
  #include <LittleFS.h> // NOSONAR
#endif

constexpr const int MAX_DALLAS=8; // nombre de sonde Dallas
bool lock_log; // lock log pour éviter les problèmes de mémoire

/// @brief  partie délicate car pas mal d'action sur la variable log_init et donc protection de la variable ( pour éviter les pb mémoire )
struct Logs {
private:

  char log_init[LOG_MAX_STRING_LENGTH];     // NOSONAR
  int MaxString = LOG_MAX_STRING_LENGTH * .9;
  

public:
  String alerte_web = "";
  // retrait des setter/getter pour les logs d'alerte web ( pour éviter les problèmes de mémoire )

/// setter log_init
public: void Set_log_init(const char* setter, bool logtime = false) {

    if (lock_log) {
      return;
    } else {
        lock_log = true;
        if (!setter) {
          lock_log = false;
          return;
        }
        // Vérifier si la longueur de la chaîne ajoutée ne dépasse pas LOG_MAX_STRING_LENGTH

        size_t setterLength = strlen(setter); // NOSONAR
        size_t logInitLength = strlen(log_init); // NOSONAR
        size_t maxLength = LOG_MAX_STRING_LENGTH - 1; // Toujours laisser de la place pour le '\0'

        bool is_protocol = (strcmp(setter, "197}11}1") == 0 || strcmp(setter, "}1") == 0);
        bool is_newline_only = (setterLength == 0 || setter[0] == '\r' || setter[0] == '\n');
        bool at_line_start = (logInitLength > 0 && log_init[logInitLength - 1] == '\n') ||
                             (logInitLength == 8 && strcmp(log_init, "197}11}1") == 0);
        bool ntp_synced = (time(nullptr) >= 1700000000);
        bool add_time = ntp_synced && !is_protocol && (logtime || (!is_newline_only && at_line_start));

        const char* stamp = add_time ? loguptime() : "";
        size_t stampLen = add_time ? strlen(stamp) : 0;

        // Vérifier si la taille totale dépasse la capacité
        if (setterLength + logInitLength + stampLen >= maxLength) {
          reset_log_init();
        } else {
          // Ajouter l'heure en début de ligne si NTP synchronisé
          if (add_time && (logInitLength + stampLen < maxLength)) {
            strncat(log_init, stamp, maxLength - logInitLength - 1); // NOSONAR
            logInitLength += stampLen;
          }

          // Ajouter le setter
          strncat(log_init, setter, maxLength - logInitLength - 1); // NOSONAR
        }
        lock_log = false;
    }
  }

  /// getter log_init
  String Get_log_init() {
    return log_init;
  }

  // clean log_init
  void clean_log_init() {
    // Vérifier si la longueur de log_init dépasse 90% de LOG_MAX_STRING_LENGTH
    if (strlen(log_init) > static_cast<size_t>(MaxString) ) {
      reset_log_init();
    }
  }

  // reset log_init
  void reset_log_init() {
    log_init[0] = '\0';
    strncat(log_init, "197}11}1", sizeof(log_init) - strlen(log_init) - 1); // NOSONAR
  }

  char *loguptime(bool day=false) {
    static char uptime_stamp[20];   // Vous devrez définir une taille suffisamment grande pour stocker votre temps
    time_t maintenant;
    time(&maintenant);
    if (day) {
      strftime(uptime_stamp, sizeof(uptime_stamp), "%d/%m/%Y %H:%M:%S ", localtime(&maintenant));
    } else {
      strftime(uptime_stamp, sizeof(uptime_stamp), "%H:%M:%S ", localtime(&maintenant));
    }
    return uptime_stamp;
  }

};  // fin de la structure Logs


#define MAX_SSR_GROUPS 3

struct SSRGroupConfig {
  bool active = false;
  char name[24] = "Groupe 1";
  uint8_t ssr_mask = 0;   // bit0=SSR1, bit1=SSR2, bit2=SSR3
  char dallas_addr[17] = "";
  uint8_t maxtemp = 60;
  uint8_t trigger = 10;
  uint16_t charge_w = 0;
  uint16_t volume_l = 200;
  uint8_t priority = 1;
  uint8_t boost_max_temp = 60;
};

struct Config {

public:
  const char *filename_conf = "/config.json";
  char hostname[16] = "192.168.1.22";   // NOSONAR
  int port = 1883;
  char Publish[100] = "domoticz/in";   // NOSONAR
  int IDXTemp = 200;
  int IDXAlarme = 202;
  int IDX = 201;
  int maxtemp = 60;
  int boost_temp = 0; // 0 = fallback to maxtemp
  int boost_duration = 0; // durée en minutes (0 = sans limite)
  int maxpow = 50;
  char child[64] = "";
  char mode[10] = "off";
  int minpow = 5;
  int startingpow = 0;
  char SubscribePV[100] = "none";
  char SubscribeTEMP[100] ="none";    // NOSONAR
  bool restart;
  bool dimmer_on_off = true;
  bool dimmer_on_off_start = true;
  /// @brief  // Somme des 3 charges déclarées dans la page web
  int charge = 1000;
  /// @brief  // Puissance de la charge 1 déclarée dans la page web
  int charge1 = 1000;
  /// @brief  // Puissance de la charge 2 déclarée dans la page web
  int charge2 = 0;
  /// @brief  // Puissance de la charge 3 déclarée dans la page web
  int charge3 = 0;
  int alternate_ssr = 0; // 0: off, 1: journalier, 2: hebdomadaire
  int dispo = 0;
  bool HA = true;
  bool HA_diag = true;
  bool JEEDOM = true;
  bool DOMOTICZ = true;
  char PVROUTER[5] = "mqtt";
  char DALLAS[17]   = "none";
  char say_my_name[32] = "";    // NOSONAR
  int trigger = 0;
  bool preheat = false;
  int mintemp = 0;
  bool auth_enabled = false;
  String auth_pass = "";
  SSRGroupConfig groups[MAX_SSR_GROUPS];
  uint8_t num_groups = 0;

  void check_trigger() {
    if (trigger < 0) { trigger = 0; }
    if (trigger > 100) { trigger = 100; }
  }

// Loads the configuration from a file
  String loadConfiguration() {
    String message = "";
    // Open file for reading
    File configFile = LittleFS.open(filename_conf, "r");

    // Allocate a temporary JsonDocument
    // Don't forget to change the capacity to match your requirements.
    // Use arduinojson.org/v6/assistant to compute the capacity.
    JsonDocument doc;

    // Deserialize the JSON document
    DeserializationError error = deserializeJson(doc, configFile);
    if (error) {
      Serial.println(F("Failed to read configuration file, using default configuration"));
      message = "Failed to read file config File, use default\r\n";
    }
    // Copy values from the JsonDocument to the Config

    /// en cas de reboot étranges, il sera bon de passer sur un format de type doc["hostname"].as<String>().c_str() pour éviter les problèmes de mémoire
    /// --> Exception 9: LoadStoreAlignmentCause: Load or store to an unaligned address. cas survenu avec les configuration MQTT
    auto hostnamevalue = doc["hostname"].as<String>();
    strlcpy(hostname, hostnamevalue.c_str(), sizeof(hostname));

    port = doc["port"] | 1883;

    auto PublishValue = doc["Publish"].as<String>();
    strlcpy(Publish, PublishValue.c_str(), sizeof(Publish));

    IDXTemp = doc["IDXTemp"] | 200;
    maxtemp = doc["maxtemp"] | 60;
    boost_temp = doc["boost_temp"] | 0;
    boost_duration = doc["boost_duration"] | 0;
    IDXAlarme = doc["IDXAlarme"] | 202;
    IDX = doc["IDX"] | 201;
    startingpow = doc["startingpow"] | 0;
    minpow = doc["minpow"] | 5;
    maxpow = doc["maxpow"] | 50;
    charge = doc["charge"] | 1000;
    charge1 = doc["charge1"] | 1000;
    charge2 = doc["charge2"] | 0;
    charge3 = doc["charge3"] | 0;
    alternate_ssr = doc["alternate_ssr"] | 0;
    trigger = doc["trigger"] | 10;
    mintemp = doc["mintemp"] | 0;
    auth_enabled = doc["auth_enabled"] | false;
    auth_pass = doc["auth_pass"] | "";
    check_trigger();

    auto Publishchild = doc["child"].as<String>();
    strlcpy(child, Publishchild.c_str(), sizeof(child));

    auto Publishmode = doc["mode"].as<String>();
    strlcpy(mode, Publishmode.c_str(), sizeof(mode));

    auto PublishSubscribePV = doc["SubscribePV"].as<String>();
    strlcpy(SubscribePV, PublishSubscribePV.c_str(), sizeof(SubscribePV));

    auto PublishSubscribeTEMP = doc["SubscribeTEMP"].as<String>();
    strlcpy(SubscribeTEMP, PublishSubscribeTEMP.c_str(), sizeof(SubscribeTEMP));

    // as<bool>() accepte true/false ET 0/1 ; "| true" renverrait true si la valeur stockée est un int
    dimmer_on_off = doc["dimmer_on_off"].isNull() ? true : doc["dimmer_on_off"].as<bool>();
    dimmer_on_off_start = dimmer_on_off; // initialisation de dimmer_on_off_start avec la valeur de dimmer_on_off
    HA = doc["HA"] | true;
    HA_diag = doc["HA_diag"] | true;
    JEEDOM = doc["JEEDOM"] | true;
    DOMOTICZ = doc["DOMOTICZ"] | true;

    auto PublishPVROUTER = doc["PVROUTER"].as<String>();
    strlcpy(PVROUTER, PublishPVROUTER.c_str(), sizeof(PVROUTER));

    auto PublishDALLAS = doc["DALLAS"].as<String>();
    strlcpy(DALLAS, PublishDALLAS.c_str(), sizeof(DALLAS));

    auto Publishsay_my_name = doc["name"].as<String>();
    if (strcmp(Publishsay_my_name.c_str(), "") == 0 || strcmp(Publishsay_my_name.c_str(), "null" ) == 0 ) {
      strcpy(say_my_name, ("Dimmer-"+WiFi.macAddress().substring(12,14)+ WiFi.macAddress().substring(15,17)).c_str());
    }
    else strlcpy(say_my_name, Publishsay_my_name.c_str(), sizeof(say_my_name));

    configFile.close();

    // Chargement ou migration automatique des groupes SSR
    if (doc["groups"].is<JsonArray>()) {
      JsonArray arr = doc["groups"].as<JsonArray>();
      num_groups = 0;
      for (JsonObject g : arr) {
        if (num_groups >= MAX_SSR_GROUPS) break;
        SSRGroupConfig &gr = groups[num_groups];
        gr.active = g["active"] | true;
        strlcpy(gr.name, g["name"] | "Groupe", sizeof(gr.name));
        gr.ssr_mask = g["ssr_mask"] | 0;
        strlcpy(gr.dallas_addr, g["dallas_addr"] | DALLAS, sizeof(gr.dallas_addr));
        gr.maxtemp = g["maxtemp"] | maxtemp;
        gr.trigger = g["trigger"] | trigger;
        gr.charge_w = g["charge_w"] | 0;
        gr.volume_l = g["volume_l"] | 200;
        gr.priority = g["priority"] | (num_groups + 1);
        gr.boost_max_temp = g["boost_max_temp"] | 60;
        num_groups++;
      }
    } else {
      num_groups = 0;
    }

    return message;
  }

//***********************************
//************* Gestion de la configuration - sauvegarde du fichier de configuration
//***********************************

  String saveConfiguration() {
    String message = "";
    check_trigger();
    // Open file for writing
    File configFile = LittleFS.open(filename_conf, "w");
    if (!configFile) {
      Serial.println(F("Failed to open config file for writing"));
      return "Failed to open config file for writing\r\n";
    }

    // Allocate a temporary JsonDocument
    // Don't forget to change the capacity to match your requirements.
    // Use arduinojson.org/assistant to compute the capacity.
    JsonDocument doc;

    // Set the values in the document
    doc["hostname"] = hostname;
    doc["port"] = port;
    doc["Publish"] = Publish;
    doc["IDXTemp"] = IDXTemp;
    doc["maxtemp"] = maxtemp;
    doc["boost_temp"] = boost_temp;
    doc["boost_duration"] = boost_duration;
    doc["IDXAlarme"] = IDXAlarme;
    doc["IDX"] = IDX;
    doc["startingpow"] = startingpow;
    doc["minpow"] = minpow;
    doc["maxpow"] = maxpow;
    doc["child"] = child;
    doc["mode"] = mode;
    doc["SubscribePV"] = SubscribePV;
    doc["SubscribeTEMP"] = SubscribeTEMP;
    doc["dimmer_on_off"] = dimmer_on_off_start;
    doc["charge"] = charge;
    doc["HA"] = HA;
    doc["HA_diag"] = HA_diag;
    doc["JEEDOM"] = JEEDOM;
    doc["DOMOTICZ"] = DOMOTICZ;
    doc["PVROUTER"] = PVROUTER;
    doc["DALLAS"] = DALLAS;
    doc["name"] = say_my_name;
    doc["charge1"] = charge1;
    doc["charge2"] = charge2;
    doc["charge3"] = charge3;
    doc["alternate_ssr"] = alternate_ssr;
    doc["trigger"] = trigger;
    doc["mintemp"] = mintemp;
    doc["auth_enabled"] = auth_enabled;
    doc["auth_pass"] = auth_pass;

    JsonArray arr = doc["groups"].to<JsonArray>();
    for (uint8_t i = 0; i < num_groups && i < MAX_SSR_GROUPS; i++) {
      JsonObject g = arr.add<JsonObject>();
      g["active"] = groups[i].active;
      g["name"] = groups[i].name;
      g["ssr_mask"] = groups[i].ssr_mask;
      g["dallas_addr"] = groups[i].dallas_addr;
      g["maxtemp"] = groups[i].maxtemp;
      g["trigger"] = groups[i].trigger;
      g["charge_w"] = groups[i].charge_w;
      g["volume_l"] = groups[i].volume_l;
      g["priority"] = groups[i].priority;
      g["boost_max_temp"] = groups[i].boost_max_temp;
    }

    // Serialize JSON to file
    if (serializeJson(doc, configFile) == 0) {
      Serial.println(F("Failed to write to file"));
      message = "Failed to write to file\r\n";
    }
    // Close the file
    configFile.close();
    return message;
  }

  void calcul_charge() {
    charge = charge1 + charge2 + charge3;
  }

  int get_start_ssr() {
    int active[3];
    int n = 0;
    if (charge1 > 0) active[n++] = 1;
    if (charge2 > 0) active[n++] = 2;
    if (charge3 > 0) active[n++] = 3;
    if (n == 0) return 0;
    int offset = 0;
    if (n > 1 && alternate_ssr > 0) {
      time_t now = time(nullptr);
      if (now > 1700000000L) {
        long period = (alternate_ssr == 1) ? (now / 86400L) : ((now + 3L * 86400L) / 604800L);
        offset = period % n;
      }
    }
    return active[offset];
  }

  int get_group_start_ssr(uint8_t ssr_mask) {
    int active[3];
    int n = 0;
    if ((ssr_mask & 1) && charge1 > 0) active[n++] = 1;
    if ((ssr_mask & 2) && charge2 > 0) active[n++] = 2;
    if ((ssr_mask & 4) && charge3 > 0) active[n++] = 3;
    if (n == 0) return 0;
    int offset = 0;
    if (n > 1 && alternate_ssr > 0) {
      time_t now = time(nullptr);
      if (now > 1700000000L) {
        long period = (alternate_ssr == 1) ? (now / 86400L) : ((now + 3L * 86400L) / 604800L);
        offset = period % n;
      }
    }
    return active[offset];
  }

};  // fin de la structure Config

///// structure MQTT

struct Mqtt {
public:
  const char *filename_mqtt = "/mqtt.json";
  bool mqtt;
  char username[64] = "mosquitto";   // NOSONAR
  char password[64] = "mosquitto";   // NOSONAR

  String loadmqtt() {
    // Open file for reading
    String message = "";
    File configFile = LittleFS.open(filename_mqtt, "r");

    // Allocate a temporary JsonDocument
    // Don't forget to change the capacity to match your requirements.
    // Use arduinojson.org/v6/assistant to compute the capacity.
    JsonDocument doc;

    // Deserialize the JSON document
    DeserializationError error = deserializeJson(doc, configFile);
    if (error) {
      Serial.println(F("Failed to read MQTT config "));
      return message = "Failed to read MQTT config\r\n";
    }

    // Copy values from the JsonDocument to the Config
    auto usernameValue = doc["MQTT_USER"].as<String>();
    strlcpy(username, usernameValue.c_str(), sizeof(username));

    auto passwordValue = doc["MQTT_PASSWORD"].as<String>();
    strlcpy(password, passwordValue.c_str(), sizeof(password));

    mqtt = doc["mqtt"] | true;

    configFile.close();

    return message;
  }

  String savemqtt() {
    // Open file for writing
    File configFile = LittleFS.open(filename_mqtt, "w");
    String message = filename_mqtt;
    if (!configFile) {
      Serial.println(F("Failed to open config file for writing in function Save configuration"));
      return "Failed to open config file for writing in function Save configuration\r\n";
    }

    // Allocate a temporary JsonDocument
    // Don't forget to change the capacity to match your requirements.
    // Use arduinojson.org/assistant to compute the capacity.
    JsonDocument doc;

    // Set the values in the document
    doc["MQTT_USER"] = username;
    doc["MQTT_PASSWORD"] = password;
    doc["mqtt"] = mqtt;
    if (serializeJson(doc, configFile) == 0) {
      Serial.println(F("Failed to write to file in function Save configuration "));
      message = "Failed to write MQTT config\r\n";
    }

    // Close the file
    configFile.close();
    // config.restart = true; /// à voir si on rajoute pour reboot après config MQTT
    return message;
  }


};  // fin de la structure Mqtt

struct Wifi_struct {
public:
  char static_ip[16];
  char static_sn[16];
  char static_gw[16];
};

/// variables globales
struct System {
  /// @brief  température actuelle
  SafeVar<float> celsius[MAX_DALLAS] = {0.00};
  /// @brief  puissance actuelle en %
  SafeVar<float> puissance;
  /// @brief  puissance actuelle en Watt
  SafeVar<int> puissancewatt=0;
  /// @brief  puissance max locale en Watt
  int puissancemax=0;
  /// @brief  puissance dispo en watt
  int puissance_dispo=0;

  bool change=0;
  /// @brief état du ventilateur
  bool cooler=false;
  /// @brief  puissance cumulée en Watt (remonté par l'enfant toute les 10 secondes)
  int puissance_cumul=0;
  /// @brief etat de la surchauffe
  int dallas_maitre=0;
  /// @brief sonde principale
  bool security=0;
  /// @brief indique qu'une première température valide a été lue
  bool dallas_valid=false;
  /// @brief raison du dernier reboot (initialisée au boot)
  char reset_reason_str[32] = "unknown";
  /// @brief  état ping
  bool ping=false;
  const char pingurl[35] = "ota.apper-solaire.org";
  int pingfail=0;
  bool lock_mqtt=false; // pour éviter les conflits de mémoire entre http et mqtt

  void wait_unlock_mqtt() {
      // on limite le temps de blocage à 3 secondes pour éviter les reboot sur blocage
      time_t start = time(nullptr);
      while (lock_mqtt) {
        delay(50);
        if (time(nullptr) - start > 3) {
          lock_mqtt = false;
          break;
        }
      }
 }

};  // fin de la structure System

struct epoc {
public:
  int heure;
  int minute;
  int seconde;
  int jour;
  int mois;
  int annee;
  int weekday;
};  // fin de la structure epoc

#endif