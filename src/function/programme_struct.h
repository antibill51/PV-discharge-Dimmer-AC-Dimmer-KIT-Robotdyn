#ifndef PROGRAMME_STRUCT_H
#define PROGRAMME_STRUCT_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include "function/unified_dimmer.h"

extern gestion_puissance unified_dimmer;
extern System sysvar;
#if defined(ESP32) || defined(ESP32ETH)
  #include <FS.h>
  #include "SPIFFS.h"
  #define LittleFS SPIFFS
#else
  #include <LittleFS.h>
#endif

// Déclaration anticipée de check_data si nécessaire
inline bool check_data(const char* time_str) {
    if (!time_str || strlen(time_str) < 5) return true;
    if (time_str[2] != ':') return true;
    return false;
}

//////// structure pour les programmateurs.
struct Programme {
public:
  char heure_demarrage[6];  // NOSONAR
  char heure_arret[6];  // NOSONAR
  int temperature=50;
  bool run;
  int heure;
  int minute;

  int seuil_start;
  int seuil_stop;
  int seuil_temperature;
  int puissance=100;
  int duree=120;
  bool mode_cible = false;
  bool cible_en_cours = false;
  int volume_cumulus = 200;
  char heure_cible[6] = "07:00";  // NOSONAR
  char last_heure_cible_log[6] = "";  // NOSONAR
  int last_duree_min = 0;
  float coeff_chauffe = 1.0f;

private:
  bool security = false;
  unsigned long cible_start_ms = 0;
  float cible_start_temp = 0.0f;
  int cible_charge_w = 0;
  String name;

/// setter pour le nom du programme
public: void set_name(String name) {
    this->name = name;
  }


/// @brief sauvegarde
/// @param programme_conf
public: void saveProgramme() {
    const char * c_file = name.c_str();    // NOSONAR
    JsonDocument doc;

    //// vérification cohérence des données
    if (check_data(heure_demarrage)) {strlcpy(heure_demarrage, "00:00", sizeof(heure_demarrage)); }
    if (check_data(heure_arret)) {strlcpy(heure_arret, "00:00", sizeof(heure_arret)); }

    // Set the values in the document
    doc["heure_demarrage"] = heure_demarrage;
    doc["heure_arret"] = heure_arret;
    doc["temperature"] = temperature;
    doc["seuil_start"] = seuil_start;
    doc["seuil_stop"] = seuil_stop;
    doc["seuil_temperature"] = seuil_temperature;
    doc["puissance"] = puissance;
    doc["duree"] = duree;
    doc["mode_cible"] = mode_cible;
    doc["cible_en_cours"] = cible_en_cours;
    doc["volume_cumulus"] = volume_cumulus;
    doc["heure_cible"] = heure_cible;
    doc["coeff_chauffe"] = coeff_chauffe;

    // Open file for writing
    File configFile = LittleFS.open(c_file, "w");
    if (!configFile) {
      Serial.println(F("Failed to open config file for writing"));
      return;
    }

    // Serialize JSON to file
    if (serializeJson(doc, configFile) == 0) {
      Serial.println(F("Failed to write to file"));
    }
    configFile.close();
  }

  /// @brief chargement
  /// @param programme_conf


public: bool loadProgramme() {
    const char * c_file = name.c_str();    // NOSONAR
    File configFile = LittleFS.open(c_file, "r");

    // Allocate a temporary JsonDocument
    // Don't forget to change the capacity to match your requirements.
    // Use arduinojson.org/v6/assistant to compute the capacity.
    JsonDocument doc;

    // Deserialize the JSON document
    DeserializationError error = deserializeJson(doc, configFile);
    if (error) {
      Serial.println(F("Failed to read minuterie config "));
      return false;
    }

    strlcpy(heure_demarrage,                           // <- destination
            doc["heure_demarrage"] | "00:00",          // <- source
            sizeof(heure_demarrage));                  // <- destination's capacity

    strlcpy(heure_arret,                               // <- destination
            doc["heure_arret"] | "00:00",              // <- source
            sizeof(heure_arret));                      // <- destination's capacity
    temperature = doc["temperature"] | 50;             // defaut à 50 °
    seuil_start = doc["seuil_start"] | 0;              // defaut à 0 %°
    seuil_stop = doc["seuil_stop"] | 0;                // defaut à sans arret %
    seuil_temperature = doc["seuil_temperature"] | 0;  // defaut à 0 °
    puissance = doc["puissance"] | 100;                // defaut à 100 %
    duree = doc["duree"] | 120;                        // defaut à 120 min
    mode_cible = doc["mode_cible"] | false;
    cible_en_cours = doc["cible_en_cours"] | false;
    volume_cumulus = doc["volume_cumulus"] | 200;
    strlcpy(heure_cible, doc["heure_cible"] | "07:00", sizeof(heure_cible));
    coeff_chauffe = doc["coeff_chauffe"] | 1.0f;
    if (coeff_chauffe < 0.35f || coeff_chauffe > 1.20f) coeff_chauffe = 1.0f;

    configFile.close();
    return true;
  }

  /// Calcule heure_demarrage et heure_arret à partir de heure_cible, volume_cumulus, temperature cible et T_actuelle
  /// Retourne true si heure_demarrage a changé
  bool update_heure_cible(float temp_actuelle, int charge_w, bool force = false) {
    if (!mode_cible || check_data(heure_cible)) return false;
    int hc = 0, mc = 0;
    if (sscanf(heure_cible, "%d:%d", &hc, &mc) != 2) return false;

    if (force) {
      cible_en_cours = false;
    } else if (cible_en_cours) {
      struct tm timeinfo;
      memset(&timeinfo, 0, sizeof(timeinfo));
      int hd = 0, md = 0, ha = 0, ma = 0;
      if (getLocalTime(&timeinfo) &&
          !check_data(heure_demarrage) && !check_data(heure_arret) &&
          sscanf(heure_demarrage, "%d:%d", &hd, &md) == 2 &&
          sscanf(heure_arret, "%d:%d", &ha, &ma) == 2 &&
          strcmp(heure_demarrage, heure_arret) != 0) {
        int now_m = timeinfo.tm_hour * 60 + timeinfo.tm_min;
        int deb_m = hd * 60 + md;
        int fin_m = ha * 60 + ma;
        bool in_window = (fin_m > deb_m) ? (now_m >= deb_m && now_m < fin_m) : (now_m >= deb_m || now_m < fin_m);
        if (in_window) {
          return false; // Conserve heure_demarrage pendant la fenêtre active (y compris après reboot)
        }
      }
      cible_en_cours = false;
      saveProgramme();
    }

    snprintf(heure_arret, sizeof(heure_arret), "%02d:%02d", hc, mc);

    if (temp_actuelle <= -50.0f || charge_w <= 0 || volume_cumulus <= 0) return false;
    float delta_t = (float)temperature - temp_actuelle;
    if (delta_t <= 0.0f) {
      last_duree_min = 0;
      strlcpy(heure_demarrage, heure_arret, sizeof(heure_demarrage));
    } else {
      float p_eff = (float)charge_w * ((puissance > 0) ? (float)puissance / 100.0f : 1.0f);
      float e_wh = (float)volume_cumulus * 1.163f * delta_t;
      float coeff = (coeff_chauffe >= 0.35f && coeff_chauffe <= 1.20f) ? coeff_chauffe : 1.0f;
      int duree_min = (int)ceilf((e_wh / p_eff) * 60.0f * coeff);
      if (duree_min < 1) duree_min = 1;
      if (duree_min > 720) duree_min = 720;
      last_duree_min = duree_min;

      int total_cible = hc * 60 + mc;
      int total_debut = (total_cible - duree_min + 1440) % 1440;
      snprintf(heure_demarrage, sizeof(heure_demarrage), "%02d:%02d", total_debut / 60, total_debut % 60);
    }

    if (strcmp(heure_demarrage, last_heure_cible_log) != 0) {
      strlcpy(last_heure_cible_log, heure_demarrage, sizeof(last_heure_cible_log));
      return true;
    }
    return false;
  }

  void start_cible_learning(float temp_actuelle, int charge_w) {
    if (!mode_cible || temp_actuelle <= -50.0f || charge_w <= 0) return;
    cible_start_ms = millis() ? millis() : 1;
    cible_start_temp = temp_actuelle;
    cible_charge_w = charge_w;
  }

  /// Met à jour coeff_chauffe (EMA) en fin de cycle cible. Retourne true si coeff_chauffe a changé.
  bool finish_cible_learning(float temp_actuelle) {
    if (cible_start_ms == 0) return false;
    float duree_reelle_min = (float)(millis() - cible_start_ms) / 60000.0f;
    float start_temp = cible_start_temp;
    int charge_w = cible_charge_w;
    cible_start_ms = 0;

    if (!mode_cible || duree_reelle_min < 10.0f) return false;

    if (security) {
      float delta_t = (float)temperature - start_temp;
      if (delta_t < 3.0f || charge_w <= 0 || volume_cumulus <= 0) return false;
      float p_eff = (float)charge_w * ((puissance > 0) ? (float)puissance / 100.0f : 1.0f);
      float e_wh = (float)volume_cumulus * 1.163f * delta_t;
      float duree_theo = (e_wh / p_eff) * 60.0f;
      if (duree_theo <= 0.0f) return false;
      float ratio = duree_reelle_min / duree_theo;
      if (ratio < 0.35f) ratio = 0.35f;
      if (ratio > 1.20f) ratio = 1.20f;
      coeff_chauffe = 0.70f * coeff_chauffe + 0.30f * ratio;
      if (coeff_chauffe < 0.35f) coeff_chauffe = 0.35f;
      if (coeff_chauffe > 1.20f) coeff_chauffe = 1.20f;
      return true;
    }

    if (temp_actuelle > -50.0f && temp_actuelle < (float)temperature - 0.5f) {
      coeff_chauffe += 0.05f;
      if (coeff_chauffe > 1.20f) coeff_chauffe = 1.20f;
      return true;
    }
    return false;
  }

  void commande_run(){
    run=true;

  }

  bool start_progr() {
    struct tm timeinfo;  // Variable locale
    memset(&timeinfo, 0, sizeof(timeinfo));

    if (!getLocalTime(&timeinfo)) {
        Serial.println("Échec récupération heure");
        return false;
    }

    /// test de la sécurité avant relance
    if (security && ( sysvar.celsius[sysvar.dallas_maitre]> float(temperature*0.95) ) )  { return false; }
    security = false;

    int heures;
    int minutes;

    sscanf(heure_demarrage, "%d:%d", &heures, &minutes);

    int heures_debut, minutes_debut;
    int heures_fin, minutes_fin;
    
    sscanf(heure_demarrage, "%d:%d", &heures_debut, &minutes_debut);
    sscanf(heure_arret, "%d:%d", &heures_fin, &minutes_fin);

    // si heure_demarrage == heure_arret alors on retourne false ( correction du bug si pas de programmation)
    if (strcmp(heure_demarrage, heure_arret) == 0) {
      return false;
    }

    // Heure actuelle en minutes depuis minuit
    int now = timeinfo.tm_hour * 60 + timeinfo.tm_min;
    int debut = heures_debut * 60 + minutes_debut;
    int fin = heures_fin * 60 + minutes_fin;

    // Démarrage exact
    if (heures_debut == timeinfo.tm_hour && minutes_debut == timeinfo.tm_min &&
        sysvar.celsius[sysvar.dallas_maitre] < temperature) {
        commande_run();
        return true;
    }

    // Vérifier si on est dans la plage horaire
    bool dans_plage;
    if (fin > debut) {
        // Plage normale (ex: 08:00 -> 18:00)
        dans_plage = (now > debut && now < fin);
    } else {
        // Plage qui traverse minuit (ex: 23:00 -> 01:00)
        dans_plage = (now > debut || now < fin);
    }

    if (dans_plage && sysvar.celsius[sysvar.dallas_maitre] < temperature) {
        commande_run();
        return true;
    }
    
    return false;
}

  bool stop_progr() {
    struct tm timeinfo;  // Variable locale
    // Initialisez timeinfo avant d'utiliser
    memset(&timeinfo, 0, sizeof(timeinfo));

    if (!getLocalTime(&timeinfo)) {
        return false;
    }

    int heures;
    int minutes;

    /// sécurité temp (uniquement si temperature > 0)
    if (temperature > 0 && sysvar.celsius[sysvar.dallas_maitre] >= temperature) {
      run=false;
      security = true;
      // protection flicking
      sscanf(heure_demarrage, "%d:%d", &heures, &minutes);

      if (heures == timeinfo.tm_hour && minutes == timeinfo.tm_min) {
        delay(15000);
      }
      return true;
    }

    /// arrêt à l'heure de fin (uniquement si heure_arret est définie)
    if (heure_arret[0] != '\0') {
      sscanf(heure_arret, "%d:%d", &heures, &minutes);

      if(getLocalTime(&timeinfo)) {
        if (heures == timeinfo.tm_hour && minutes == timeinfo.tm_min) {
          run=false;
          return true;
        }
      }
    }
    return false;
  }

  /// démarrage si le seuil est atteint
  bool start_seuil() {
    if ( unified_dimmer.get_power() >= seuil_start && sysvar.celsius[sysvar.dallas_maitre]< seuil_temperature &&
         seuil_start != seuil_stop) {
      return true;
    }
    return false;
  }

  /// arrêt si le seuil est atteint
  bool stop_seuil() {
    if ( unified_dimmer.get_power() >= seuil_stop && seuil_start != seuil_stop &&
         sysvar.celsius[sysvar.dallas_maitre]> seuil_temperature) {
      return true;
    }
    return false;
  }

  /// arret si seuil temp est atteint
  bool stop_seuil_temp() {
    if ( sysvar.celsius[sysvar.dallas_maitre]>= seuil_temperature && seuil_temperature != 0) {
      return true;
    }
    return false;
  }

  /// vérification de la conformité de la donnée heure_demarrage[6];
  bool check_data(char data[6]){
    int heures;
    int minutes;
    int result = sscanf(data, "%d:%d", &heures, &minutes);
    if (result != 2) {
      Serial.println("Erreur de lecture de l'heure");
      return true;
    }
    if (heures >= 0 && heures <= 23 && minutes >= 0 && minutes <= 59) {
      return false;
    }
    Serial.println("Erreur de lecture de l'heure");
    return true;
  }

};

#endif
