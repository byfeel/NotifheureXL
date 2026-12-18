// ******************************************************************
// Theme HOME : capteur de temperature ( DHT ou DS18B20 )
// Meme interface quel que soit le capteur choisi dans pins.h :
//   homeBegin()                 initialisation ( setup )
//   homeRead(t , h)             lecture : temperature °C , humidité %
//                               h = NAN si le capteur ne mesure pas l'humidité
//                               retourne false si pas de capteur / erreur
//   homeModel()                 nom du capteur detecté
//   homeStatus()                etat du capteur ( texte )
// ******************************************************************
#pragma once
#include <Arduino.h>
#include "pins.h"
#include <DHTesp.h>   // aussi utilisé pour les calculs ( point de rosée , indice de chaleur ... )

// objet DHT : toujours present pour les fonctions de calcul
static DHTesp dht;

#if OPT_HOME && HOME_SENSOR == SENSOR_DS18B20
  #include <OneWire.h>
  #include <DallasTemperature.h>
  static OneWire _homeOneWire(HOME_PIN);
  static DallasTemperature _homeDS(&_homeOneWire);
  static bool _homeFound = false;
  static float _homeLastT = NAN;
  static uint32_t _homeLastReq = 0;
#endif

inline void homeBegin() {
#if !OPT_HOME
  return;
#elif HOME_SENSOR == SENSOR_DHT
  dht.setup(HOME_PIN, DHTesp::AUTO_DETECT);
#elif HOME_SENSOR == SENSOR_DS18B20
  _homeDS.begin();
  _homeDS.setWaitForConversion(false);   // conversion non bloquante ( ~750 ms )
  _homeFound = _homeDS.getDeviceCount() > 0;
  if (_homeFound) {
    _homeDS.requestTemperatures();
    _homeLastReq = millis();
  }
#else
  #error "HOME_SENSOR inconnu ( voir pins.h )"
#endif
}

inline bool homeRead(float &t, float &h) {
  t = NAN; h = NAN;
#if !OPT_HOME
  return false;
#elif HOME_SENSOR == SENSOR_DHT
  t = dht.getTemperature();
  h = dht.getHumidity();
  return !isnan(t) && !isnan(h);
#elif HOME_SENSOR == SENSOR_DS18B20
  if (!_homeFound) return false;
  // resultat de la conversion precedente , puis nouvelle conversion
  if (millis() - _homeLastReq >= 800) {
    float v = _homeDS.getTempCByIndex(0);
    _homeLastT = (v == DEVICE_DISCONNECTED_C) ? NAN : v;
    _homeDS.requestTemperatures();
    _homeLastReq = millis();
  }
  t = _homeLastT;
  return !isnan(t);
#endif
}

inline String homeModel() {
#if !OPT_HOME
  return "Aucun";
#elif HOME_SENSOR == SENSOR_DHT
  switch (dht.getModel()) {
    case DHTesp::DHT11 : return "DHT11";
    case DHTesp::DHT22 :
    case DHTesp::AM2302 :
    case DHTesp::RHT03 : return "DHT22";
    default : return "Inconnu";
  }
#elif HOME_SENSOR == SENSOR_DS18B20
  return _homeFound ? "DS18B20" : "Inconnu";
#endif
}

inline String homeStatus() {
#if !OPT_HOME
  return "Option absente";
#elif HOME_SENSOR == SENSOR_DHT
  return String(dht.getStatusString());
#elif HOME_SENSOR == SENSOR_DS18B20
  return _homeFound ? (isnan(_homeLastT) ? "ERREUR" : "OK") : "Capteur absent";
#endif
}
