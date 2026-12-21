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
  // txPin : fil RX du DFPlayer , selon le cablage choisi ( page Matériel )
  inline void audioSerialBegin(int8_t txPin) { mySoftwareSerial.begin(9600, SWSERIAL_8N1, AUDIOPINTX, txPin); }
#else
  static AudioSerialType mySoftwareSerial(2);   // UART2
  // fil TX du DFPlayer -> AUDIOPINTX ( RX ESP ) , fil RX du DFPlayer -> AUDIOPINRX ( TX ESP )
  inline void audioSerialBegin(int8_t txPin) { (void)txPin; mySoftwareSerial.begin(9600, SERIAL_8N1, AUDIOPINTX, AUDIOPINRX); }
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

// ESP8266 : calibration radio complete a chaque demarrage.
// Par defaut le SDK ne la fait qu'a la mise sous tension et reutilise ensuite la calibration
// enregistree en flash : apres un redemarrage logiciel ( OTA , reboot , portail wifi ) la radio
// peut ne plus rien recevoir ( "aucun reseau" , portail AP-NotifXL en boucle ) jusqu'a ce qu'on
// debranche l'alimentation. Option 3 = calibration complete ( environ 200 ms de plus au demarrage ).
// ( fichier inclus une seule fois : NotifheureXL.ino )
#if defined(ESP8266) && !defined(RF_CAL_DEFAUT)   // RF_CAL_DEFAUT : essai de comparaison , calibration du SDK
RF_PRE_INIT() {
  system_phy_set_powerup_option(3);
}
#endif

// codes de deconnexion wifi recus pendant la connexion ( journal de demarrage )
// ex : 2 auth expirée , 15 handshake 4-way expiré , 201 box introuvable , 202 auth refusée , 204 handshake echoué
static int _wifiReasons[8];
static uint8_t _wifiReasonsN=0;
inline void _wifiAddReason(int r) {
  if (_wifiReasonsN<8) _wifiReasons[_wifiReasonsN++]=r;
}
inline void platformWifiTrackReasons() {
#if defined(ESP8266)
  static WiFiEventHandler h;
  h = WiFi.onStationModeDisconnected([](const WiFiEventStationModeDisconnected& e) { _wifiAddReason(e.reason); });
#else
  WiFi.onEvent([](WiFiEvent_t ev, WiFiEventInfo_t info) { _wifiAddReason(info.wifi_sta_disconnected.reason); },
               ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
#endif
}
inline uint8_t platformWifiReasonsCount() { return _wifiReasonsN; }

// compteur de demarrages sans wifi : conservé lors d'un redemarrage logiciel , perdu a la mise hors tension
// ESP8266 : memoire RTC utilisateur , blocs 96-97 ( le debut est utilisé par l'OTA : eboot )
#define RTC_WIFI_MAGIC 0x4E584C31UL
#if defined(ESP32)
RTC_NOINIT_ATTR static uint32_t _rtcWifiMagic;
RTC_NOINIT_ATTR static uint32_t _rtcWifiFails;
#endif
inline uint32_t platformWifiFailsGet() {
#if defined(ESP8266)
  uint32_t d[2];
  if (!ESP.rtcUserMemoryRead(96,d,sizeof(d)) || d[0]!=RTC_WIFI_MAGIC) return 0;
  return d[1];
#else
  return _rtcWifiMagic==RTC_WIFI_MAGIC ? _rtcWifiFails : 0;
#endif
}
inline void platformWifiFailsSet(uint32_t n) {
#if defined(ESP8266)
  uint32_t d[2]={RTC_WIFI_MAGIC,n};
  ESP.rtcUserMemoryWrite(96,d,sizeof(d));
#else
  _rtcWifiMagic=RTC_WIFI_MAGIC;
  _rtcWifiFails=n;
#endif
}

// puissance d'emission reduite ( ESP8266 : 17 dBm au lieu de 20.5 ) : moins de pic de courant
// au demarrage , utile si l'alimentation est un peu juste
inline void platformWifiPower() {
#if defined(ESP8266)
  WiFi.setOutputPower(17);
#endif
}

inline String platformWifiReasons() {
  String r;
  for (uint8_t i=0;i<_wifiReasonsN;i++) { if (i) r+=","; r+=String(_wifiReasons[i]); }
  if (_wifiReasonsN>=8) r+="...";
  return r.length()?r:String("aucun");
}

// memoire : plus grand bloc libre ( octets ) et fragmentation ( % )
// une page web ou un message MQTT a besoin d'un bloc d'un seul tenant
inline uint32_t platformMaxFreeBlock() {
#if defined(ESP8266)
  return ESP.getMaxFreeBlockSize();
#else
  return ESP.getMaxAllocHeap();
#endif
}
// ESP8266 seulement : sur ESP32 la memoire est en plusieurs zones separées ,
// le plus grand bloc est donc toujours bien plus petit que le total ( pas de sens )
inline uint8_t platformHeapFrag() {
#if defined(ESP8266)
  return ESP.getHeapFragmentation();
#else
  return 0;
#endif
}

// raison du dernier redemarrage ( journal de demarrage )
inline String platformResetReason() {
#if defined(ESP8266)
  return ESP.getResetReason();
#else
  return String((int)esp_reset_reason());
#endif
}

// Reboot
// ESP8266 : un redemarrage avec le wifi encore actif peut bloquer au demarrage suivant
// ( il faut alors debrancher l'alimentation ) : on coupe le wifi proprement avant ,
// sans effacer les identifiants enregistrés ( persistent false )
inline void platformRestart() {
#if defined(ESP8266)
  WiFi.persistent(false);
  WiFi.disconnect(false);   // envoie la deconnexion a la box ( libere la place tout de suite )
  delay(300);               // laisse partir la trame avant de couper la radio
  WiFi.mode(WIFI_OFF);
  delay(100);
#endif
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

// Detection de la photocellule ( au demarrage )
// ESP8266 : A0 est tiré a GND par le pont diviseur du D1 mini -> moyenne ~0 si absente
// ESP32   : test d'impedance avec les resistances internes ( ~45k ) :
//           broche en l'air  -> la lecture suit la resistance interne ( ecart pull-up / pull-down enorme )
//           pont photocellule -> lecture peu influencée ( resistance fixe <= 22k )
//           broches 34 a 39 sans resistance interne : ancienne methode ( resistance ~100k vers GND requise )
#if defined(ESP32)
  #include <driver/adc.h>
  #include <driver/gpio.h>
#endif
inline bool platformPhotocellPresent(uint8_t pin, bool debug=false) {
#if defined(ESP32)
  int ch = digitalPinToAnalogChannel(pin);
  if (ch >= 0 && ch < 8 && pin < 34) {          // ADC1 avec resistances internes
    analogRead(pin);                            // configure ADC et broche ( mode analogique )
    long up=0, down=0;
    gpio_pulldown_dis((gpio_num_t)pin);
    gpio_pullup_en((gpio_num_t)pin);
    delay(10);
    for (int i=0;i<8;i++) { up += adc1_get_raw((adc1_channel_t)ch); delay(2); }
    gpio_pullup_dis((gpio_num_t)pin);
    gpio_pulldown_en((gpio_num_t)pin);
    delay(10);
    for (int i=0;i<8;i++) { down += adc1_get_raw((adc1_channel_t)ch); delay(2); }
    gpio_pulldown_dis((gpio_num_t)pin);
    up/=8; down/=8;                              // 0 - 4095
    if (debug) Serial.printf("photocellule : pull-up %ld , pull-down %ld\n", up, down);
    return (up - down) < 1365;                   // ecart < 1/3 de la plage -> pont diviseur present
  }
#endif
  long s=0;
  for (int i=0;i<6;i++) { s += platformAnalogRead(pin); delay(150); }
  if (debug) Serial.println("photocellule : moyenne " + String(s/6));
  return (s/6) > 12;
}

// Description de la plateforme ( /getInfo et interface web )
inline String platformChipInfo() {
#if defined(ESP8266)
  return "ESP8266EX - " + String(ESP.getCpuFreqMHz()) + " MHz - flash " + String(ESP.getFlashChipRealSize()/1048576) + " Mo";
#else
  return String(ESP.getChipModel()) + " rev" + String(ESP.getChipRevision()) + " - " + String(ESP.getChipCores()) + " coeurs "
         + String(ESP.getCpuFreqMHz()) + " MHz - flash " + String(ESP.getFlashChipSize()/1048576) + " Mo";
#endif
}

// Desactive l'economie d'energie WiFi ( modem-sleep , actif par defaut sur les deux puces ) :
// ESP32 : 0.5 a 4 s de latence , interface web inutilisable
// ESP8266 : paquets perdus , transferts web coupés ( fichiers tronqués ) et lenteurs
inline void platformWifiNoSleep() {
#if defined(ESP8266)
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
#else
  WiFi.setSleep(false);
#endif
}

// mDNS : traitement periodique ( ESP8266 uniquement , automatique sur ESP32 )
inline void platformMdnsUpdate() {
#if defined(ESP8266)
  MDNS.update();
#endif
}

// Delai max de connexion d'un client TCP ( evite les blocages si serveur absent )
inline void platformClientTimeout(WiFiClient &client, uint32_t ms) {
#if defined(ESP8266)
  client.setTimeout(ms);
#else
  client.setTimeout((ms + 999) / 1000);   // ESP32 core 2.x : en secondes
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
