#ifndef UNIFIED_DIMMER_FUNCTIONS
#define UNIFIED_DIMMER_FUNCTIONS

// le but de cette fonction est de centraliser les commandes de dimmer  ( robotdyn et SSR ) de façon uniforme

#include <Arduino.h>
#ifdef ROBOTDYN
  #include "function/dimmer.h"
extern dimmerLamp dimmer;
extern dimmerLamp dimmer2;
extern dimmerLamp dimmer3;
#else
  #include "function/jotta.h"
#endif


// @brief  structure pour uniformiser les commandes de puissances entre robotdyn et SSR
struct gestion_puissance {
private: 
        unsigned long last_time = millis();
        char temp_buffer[128];

public: float power;


  // setter
  void set_power(float is_set_power){
    last_time = millis();
    /// si la température est supérieur à la température max on coupe tout
    if ( sysvar.celsius[sysvar.dallas_maitre]> config.maxtemp ) { is_set_power = 0; }
    else if ( is_set_power > config.maxpow )  { is_set_power = config.maxpow; }

  #ifndef SSR_ZC
    if ( is_set_power > 0 ) {dimmer.setState(ON); 
      #ifdef outputPin2 
        dimmer3.setState(ON); dimmer2.setState(ON); 
      #endif
      }
  #endif

    this->power = is_set_power;
    /// pour le SSR
  #ifdef SSR_ZC
    ssr_burst.set_power(int(is_set_power));
  #endif

  #ifdef SSR_RANDOM
    jotta_command(int(is_set_power));
  #endif

    /// pour le dimmer robotdyn
  #ifdef ROBOTDYN
    // On transforme la puissance totale à envoyer aux dimmers en watts pour mieux les répartir entre les 3 SSR
    // Meilleure précision en float
    config.calcul_charge();
    /// eviter les divisions par 0
    float tmp_pwr_watt = 0;
    if ( int(is_set_power) >= 0 ) { tmp_pwr_watt = is_set_power * config.charge / 100; }


    int dimmer_pwr[3] = {0, 0, 0};

    // Liste des SSR actifs (charge > 0) et rotation circulaire si alternance activée
    int active[3];
    int n = 0;
    int charges[3] = {config.charge1, config.charge2, config.charge3};
    for (int i = 0; i < 3; i++) {
      if (charges[i] > 0) { active[n++] = i; }
    }

    int offset = 0;
    if (n > 1 && config.alternate_ssr > 0) {
      time_t now = time(nullptr);
      if (now > 1700000000L) {
        long period = (config.alternate_ssr == 1) ? (now / 86400L) : ((now + 3L * 86400L) / 604800L);
        offset = period % n;
      }
    }

    // Répartition de la puissance selon l'ordre tournant
    float remaining = tmp_pwr_watt;
    for (int k = 0; k < n && remaining > 0; k++) {
      int idx = active[(k + offset) % n];
      int c = charges[idx];
      if (remaining <= c) {
        dimmer_pwr[idx] = (remaining * 100.0f) / c;
        remaining = 0;
      } else {
        dimmer_pwr[idx] = 100;
        remaining -= c;
      }
    }

    int dimmer1_pwr = dimmer_pwr[0];
    int dimmer2_pwr = dimmer_pwr[1];
    int dimmer3_pwr = dimmer_pwr[2];

    Serial.println("power1" + String(dimmer1_pwr));
    // Application de la puissance à chaque dimmer
    // Dimmer1
    if ( dimmer1_pwr != dimmer.getPower() ) {
      if (dimmer1_pwr == 0 && dimmer.getState()==1) {
        dimmer.setPower(0);
        dimmer.setState(OFF);
        logging.Set_log_init("Dimmer1 Off\r\n");
        delay(50);
      }
      else if (dimmer1_pwr != 0 && dimmer.getState()==0) {
        dimmer.setState(ON);
        logging.Set_log_init("Dimmer1 On\r\n");
        delay(50);
        dimmer.setPower(dimmer1_pwr);
      }
      else { dimmer.setPower(dimmer1_pwr); }
    }
    #ifdef outputPin2
    // Dimmer2
    if ( dimmer2_pwr != dimmer2.getPower() ) {
      if (dimmer2_pwr == 0 && dimmer2.getState()==1) {
        dimmer2.setPower(0);
        dimmer2.setState(OFF);
        logging.Set_log_init("Dimmer2 Off\r\n");
        delay(50);
      }
      else if (dimmer2_pwr != 0 && dimmer2.getState()==0) {
        dimmer2.setState(ON);
        logging.Set_log_init("Dimmer2 On\r\n");
        delay(50);
        dimmer2.setPower(dimmer2_pwr);
      }
      else { dimmer2.setPower(dimmer2_pwr); }
    }

    // Dimmer3
    if ( dimmer3_pwr != dimmer3.getPower() ) {
      if (dimmer3_pwr == 0 && dimmer3.getState()==1) {
        dimmer3.setPower(0);
        dimmer3.setState(OFF);
        logging.Set_log_init("Dimmer3 Off\r\n");
        delay(50);
      }
      else if (dimmer3_pwr != 0 && dimmer3.getState()==0) {
        dimmer3.setState(ON);
        logging.Set_log_init("Dimmer3 On\r\n");
        delay(50);
        dimmer3.setPower(dimmer3_pwr);
      }
      else { dimmer3.setPower(dimmer3_pwr); }
    }
    #endif
    snprintf(temp_buffer, sizeof(temp_buffer),
             "dimmer 1: %d%%, dimmer 2: %d%%, dimmer 3: %d%%\r\n",
             dimmer1_pwr, dimmer2_pwr, dimmer3_pwr);
    logging.Set_log_init(temp_buffer);
  #endif
  }

  // getter
  float get_power(){
    // pour le ssr
    #ifdef SSR_ZC
    power = ssr_burst.get_power();
    #endif

    #ifdef SSR_RANDOM
    power = sysvar.puissance;
    #endif

    // pour le dimmer robotdyn
    #ifdef ROBOTDYN
    config.calcul_charge();
    int power1 = dimmer.getPower();
      #ifdef outputPin2
    int power2 = dimmer2.getPower();
    int power3 = dimmer3.getPower();
    power = ((float)(power1*config.charge1 + power2*config.charge2 + power3*config.charge3) / (float)config.charge);
      #else
    power = ((float)(power1*config.charge1 ) / (float)config.charge);
      #endif
    #endif
    return power;
  }

  /// @brief  migration des function de coupures des dimmers Robotdyn
  void dimmer_off()
  {
  #ifdef ROBOTDYN
    if (dimmer.getState()) {
      dimmer.setPower(0);
      dimmer.setState(OFF);
      logging.Set_log_init("Dimmer1 Off\r\n");
      delay(50);
    }
    #ifdef outputPin2
    if (dimmer2.getState()) {
      dimmer2.setPower(0);
      dimmer2.setState(OFF);
      logging.Set_log_init("Dimmer2 Off\r\n");
      delay(50);
    }
    #endif
    #ifdef outputPin3
    if (dimmer3.getState()) {
      dimmer3.setPower(0);
      dimmer3.setState(OFF);
      logging.Set_log_init("Dimmer3 Off\r\n");
      delay(50);
    }
    #endif
  #endif

  #ifdef SSR_ZC
    ssr_burst.set_power(0);
  #endif
  }

  // fonction de coupure automatique après un certain temps
  void auto_off(unsigned int delay_off) {
    if (( millis() - last_time >= delay_off*60*1000)  && (power > 0) ) {
      dimmer_off();
      Serial.println("dimmer auto off");
      last_time = millis();
    }
  }

};




#endif