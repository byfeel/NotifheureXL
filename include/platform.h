// **********************************************
// Couche de compatibilite ESP8266 / ESP32
// Toutes les differences entre les deux puces sont regroupees ici ,
// le sketch principal utilise uniquement les fonctions ci-dessous.
// **********************************************
#pragma once

#include <Arduino.h>
#include <LittleFS.h>

#if defined(ESP8266)
  //************************ ESP8266
  #include <ESP8266WiFi.h>
  #include <ESP8266WebServer.h>
  #include <ESP8266mDNS.h>
  #include <ESP8266HTTPClient.h>
  #include <coredecls.h>          // settimeofday_cb
  #include "SoftwareSerial.h"     // liaison serie DFPlayer
  #define ESP_TYPE "ESP8266"
  typedef ESP8266WebServer WebServerType;
  typedef SoftwareSerial   AudioSerialType;

#elif defined(ESP32)
  //************************ ESP32
  #include <WiFi.h>
  #include <WebServer.h>
  #include <ESPmDNS.h>
  #include <HTTPClient.h>
  #include <esp_sntp.h>
  #define ESP_TYPE "ESP32"
  typedef WebServer      WebServerType;
  typedef HardwareSerial AudioSerialType;   // UART2 materiel , plus fiable que SoftwareSerial

#else
  #error "Carte non supportee : ESP8266 ou ESP32 uniquement"
#endif

// Liaison serie DFPlayer ( pins.h doit etre inclus avant ce fichier )
#if defined(ESP8266)
  static AudioSerialType mySoftwareSerial(AUDIOPINTX, AUDIOPINRX);
  inline void audioSerialBegin() { mySoftwareSerial.begin(9600); }
#else
  static AudioSerialType mySoftwareSerial(2);   // UART2
  // fil TX du DFPlayer -> AUDIOPINTX ( RX ESP ) , fil RX du DFPlayer -> AUDIOPINRX ( TX ESP )
  inline void audioSerialBegin() { mySoftwareSerial.begin(9600, SERIAL_8N1, AUDIOPINTX, AUDIOPINRX); }
#endif

// Identifiant puce ( 24 bits ) - sert aux topics MQTT et a Home Assistant
// ESP8266 : inchangé par rapport aux versions precedentes
// ESP32   : 3 derniers octets de l'adresse MAC ( meme principe que l'ESP8266 )
inline uint32_t platformChipId() {
#if defined(ESP8266)
  return ESP.getChipId();
#else
  uint32_t id = 0;
  uint64_t mac = ESP.getEfuseMac();
  for (int i = 0; i < 17; i = i + 8) id |= ((mac >> (40 - i)) & 0xff) << i;
  return id;
#endif
}

// Nom reseau ( DHCP ) - a appeler AVANT la connexion wifi
inline void platformSetHostname(const char* name) {
#if defined(ESP8266)
  WiFi.hostname(name);
#else
  WiFi.setHostname(name);
#endif
}

inline String platformGetHostname() {
#if defined(ESP8266)
  return WiFi.hostname();
#else
  return String(WiFi.getHostname());
#endif
}

// Montage du systeme de fichiers ( ESP32 : formatage si partition vierge )
inline bool platformFSBegin() {
#if defined(ESP8266)
  return LittleFS.begin();
#else
  return LittleFS.begin(true);
#endif
}

// Infos systeme de fichiers ( debug )
inline void platformFSInfo(size_t &total, size_t &used) {
#if defined(ESP8266)
  FSInfo fsInfo;
  LittleFS.info(fsInfo);
  total = fsInfo.totalBytes;
  used = fsInfo.usedBytes;
#else
  total = LittleFS.totalBytes();
  used = LittleFS.usedBytes();
#endif
}

// Reboot
inline void platformRestart() {
  ESP.restart();
}

// Efface les identifiants wifi enregistres
inline void platformEraseWifi() {
#if defined(ESP8266)
  ESP.eraseConfig();
#else
  WiFi.disconnect(true, true);
#endif
}

// Sortie PWM ( LED interne ) : plage 0 - 1024 sur les deux puces
#define PWM_RANGE 1024
inline void platformPwmInit() {
#if defined(ESP8266)
  analogWriteRange(PWM_RANGE);   // core 3.x : 255 par defaut
#else
  analogWriteResolution(10);     // 0 - 1023 ( 1024 = toujours HIGH )
#endif
}

// Lecture analogique ramenee sur 0 - 1023 ( ESP32 : ADC 12 bits )
inline int platformAnalogRead(uint8_t pin) {
#if defined(ESP8266)
  return analogRead(pin);
#else
  return analogRead(pin) >> 2;
#endif
}

// Synchro SNTP avec regle POSIX du fuseau ( heure ete/hiver )
// cb est appele a chaque synchro reussie
typedef void (*TimeSyncCallback)();
#if defined(ESP32)
  static TimeSyncCallback _platformTimeCb = nullptr;
  static void _platformSntpCb(struct timeval *tv) { if (_platformTimeCb) _platformTimeCb(); }
#endif

inline void platformTimeSyncCallback(TimeSyncCallback cb) {
#if defined(ESP8266)
  settimeofday_cb([cb](bool from_sntp) { if (from_sntp) cb(); });
#else
  _platformTimeCb = cb;
  sntp_set_time_sync_notification_cb(_platformSntpCb);
#endif
}

inline void platformConfigTime(const char* tzRule, const char* ntpServer) {
#if defined(ESP8266)
  configTime(tzRule, ntpServer);
#else
  configTzTime(tzRule, ntpServer);
#endif
}
