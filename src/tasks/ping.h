#ifndef TASK_PING
#define TASK_PING

#include "Arduino.h"
#include "config/enums.h"

#if defined(ESP32) || defined(ESP32ETH)
// Web services
  #include "WiFi.h"
  #include "HTTPClient.h"
#else
// Web services
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
#endif

extern System sysvar;
extern WiFiClient domotic_client;


void ping() {
  if (!WiFi.isConnected()) {
    return;
  }
  // test du ping du site internet (sans reboot sur coupure WAN)
  WiFiClient ping_client;
  HTTPClient http;
  http.setTimeout(2000);
  if (!http.begin(ping_client, String(sysvar.pingurl), 80, "/ping")) {
    return;
  }
  int httpCode = http.GET();
  if (httpCode > 0) {
    Serial.printf("[HTTP PING] GET... code: %d\n", httpCode);
    if (httpCode == HTTP_CODE_OK) {
      sysvar.ping = true;
      sysvar.pingfail = 0;
    }
  } else {
    Serial.printf("[HTTP PING] GET... failed, error: %s\n", http.errorToString(httpCode).c_str());
    sysvar.pingfail++;
    if (sysvar.pingfail == 4 && sysvar.ping == true) {
      Serial.println("[HTTP PING] Internet unreachable (no reboot)");
      logging.Set_log_init("HTTP ping WAN KO (sans reboot)\r\n", true);
      sysvar.ping = false;
    }
  }
  http.end();
}

#ifdef ESP32
  void ping_32 ( void * parameter ) {
    while (true) {
      ping();
      vTaskDelay(120012 / portTICK_PERIOD_MS); // Délai de 1 seconde pour ESP32
    }
  }
#endif

#endif

