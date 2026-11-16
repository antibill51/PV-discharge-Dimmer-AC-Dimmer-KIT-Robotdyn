#ifndef MINUTEUR_FUNCTIONS
#define MINUTEUR_FUNCTIONS

#include <ArduinoJson.h> // ArduinoJson : https://github.com/bblanchon/ArduinoJson

#include <WiFiUdp.h>
#include "config/enums.h"

#if defined(ESP32) || defined(ESP32ETH)
  #include <FS.h>
  #include "SPIFFS.h"
  #define LittleFS SPIFFS // Fonctionne, mais est-ce correct?
#else
  #include <LittleFS.h> // NOSONAR
#endif

#include "config/enums.h"
#include "function/unified_dimmer.h"

extern System sysvar;
extern Config config;
extern gestion_puissance unified_dimmer;


epoc actual_time;

/// @brief /////// init du NTP
void ntpinit() {
    // Configurer le serveur NTP et le fuseau horaire
    Serial.println("Configuring NTP...");
    configTzTime("CET-1CEST-2,M3.5.0/02:00:00,M10.5.0/03:00:00", NTP_SERVER);
    
    // Attendre la synchronisation avec timeout
    Serial.print("Waiting for NTP sync");
    struct tm timeinfo;  // Variable locale
    memset(&timeinfo, 0, sizeof(timeinfo));
    
    int attempts = 0;
    const int maxAttempts = 30; // 30 secondes maximum
    
    while (!getLocalTime(&timeinfo, 1000) && attempts < maxAttempts) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    
    if (attempts >= maxAttempts) {
        Serial.println("\nFailed to sync with NTP server!");
        Serial.println("Check your WiFi connection and NTP server");
        // Optionnel : définir une heure par défaut ou redémarrer
        return;
    }
    
    Serial.println("\nNTP synchronized successfully!");
    Serial.print("Current time: ");
    Serial.println(asctime(&timeinfo));
}

#include "programme_struct.h"


#endif