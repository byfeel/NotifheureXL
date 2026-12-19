
// **********************************************
//***********************************************
//*********** NOTIFHEURE XL *********************
//***********************************************
//***********************************************
// *********  Byfeel 2019 ***********************
// **********************************************
#define ARDUINOJSON_USE_LONG_LONG 1
#define _VERSION "2.0.0"
#define _HARDWARE "NotifheureXL"
#define _VINTERFACE ""
//**************************
// Variable pour bibliotheque MQTT
#define MQTT_MAX_PACKET_SIZE 1024
// Bibliotheque à inclure
//********** eeprom / SPIFFS
#include <EEPROM.h>
// LittleFS + differences ESP8266 / ESP32 ( wifi , serveur web , mDNS , NTP ... )
#include <new>         // placement new ( afficheur )
#include "pins.h"       // brochage selon la carte
#include "platform.h"
const String espType=ESP_TYPE;
// messages serie uniquement si DEBUG actif ( option de l'interface web )
#define DBG(x)  do { if (configSys.DEBUG) Serial.println(x); } while(0)
#define DBGN(x) do { if (configSys.DEBUG) Serial.print(x); } while(0)
//*************************
// matrix
#include <MD_MAX72xx.h>
#include <MD_Parola.h>
#include <SPI.h>
// Bibliotheque police de caractére
//****** XL
#include "Big_Segment_Clock.h"
#include "bigfontext.h"
//******** small
#include "Font_smallclock.h"
#include "extAscii_ParolaFont.h"
// bibliotheque JSON
#include <ArduinoJson.h>
//NTP : client SNTP natif ( configTime ) + fuseau POSIX ( heure ete/hiver auto )
#include "tz_db.h"       // table fuseaux IANA -> regle POSIX
#include <TimeLib.h>
//#include <Timezone.h> 
#include <WiFiUdp.h>
#include <ArduinoOTA.h>
// wifimanager - Network
#include <WiFiManager.h>
#include <PubSubClient.h>  //mqtt
//*************************
// Options
//*************************
// bibliotheque temperature
// capteur de temperature ( DHT ou DS18B20 ) : voir include/pins.h
#include "home_sensor.h"
// Bibliotheque dfplayer ( mp3 )
#include "DFRobotDFPlayerMini.h"  // bibliotheque pour le DFPlayer
// bibliotheque RTTTL pour jouer les melodies
#include <NonBlockingRtttl.h>
//librairies click bouton
#include <ClickButton.h>
// bibliotheque adafruit neopixel
#include <Adafruit_NeoPixel.h>

//***************************
// admin page config
//***************************
// utilisateur "admin" , mot de passe choisi dans l'interface web ( Réglages ) et gardé en EEPROM
const char* www_username = "admin";

//*************************************************************
//**  Paramétre à ajuster en fonction de votre équipement *****
//**  type de matrices , brochage et options materiel :   *****
//**  voir include/pins.h                                  *****
//*************************************************************

// NeoPixel ( nombre de leds , type ) : voir include/pins.h
// ************************
// *********** FIN PIN ****
// ************************

//
//************************************************
//************ Options matériels par défaut ******
//************ PAS NECESSAIRE DE MODIFIER ********
//************ Configuration dans SETUP **********
//************************************************
#define LED_OUT 0  // 0 aucune , 1 Led interne , 2 relais ,3 Ring neopixel ,4 Digital output
#define AUDIO_OUT 0 // 0 aucun , 1 buzzer , 2 MP3player , 3 autres ( sortie relais ou digital)
#define BOUTON1 false
#define BOUTON2 false
// ********** DHT ***************
// Detection auto si presence DHT
// ne pas modifier , sauf si Auto ne fonctionne pas

//***************************
// Valeur par defaut config :
//***************************
#define TAILLENOTIF 4
#define TAILLECLOCK 4
#define NBZONE_SUP 0
#define MODEXL false
#define TZNAME "Europe/Paris"
#define NTPSERV "pool.ntp.org"
#define TEMPONTP 15  //Boucle NTP pour test ( environ 20 secondes au max )
#define TEMPODDHT 5 //temporisation pour affichage info DHT (min)
#define OFFSET_VALUE 60  // decalage en minute du fuseau horaire
#define OFFSET_ADJUST 0
#define DEBUG_DEF false
#define VOLUME 50 // volume audio de 0 à 100
#define _MP3START 1
#define _MP3NOTIF 3
#define TXTALARM "Votre Alarme vient de se déclencher !!!"
#define TXTMINUT "Fin Minuteur ! votre minuteur est terminé"
// gestion des effets
#define PAUSE_TIME 0
#define SCROLL_SPEED 40
// luminosité Led
#define BRIGHTNESS 30   // de 0 à 100
// historique
#define HF "NIQJ"
//**************************

// Message a afficher
#define  BUF_SIZE  160      // Taille max des notification ( nb de caractéres max )
#define MAX_HIST 10       // Nombres de message dans historique

//***************** MQTT
//mqtt server
//char mqtt_server[] = "192.168.8.210";
// basetopic
#define BASETOP "byfeel"
// Active broker
#define BROKER_VALID false
#define BROKER_IP ""
#define USERBROKER ""
#define PASSBROKER ""
#define PORT_BROKER 1883
#define TOPIC_NOTIF "/message"
#define TOPIC_OPTIONS "/options"
#define TOPIC_CONFIG "/config"
#define TOPIC_STATE "/state"
#define TEMPO_BROKER 120  // 120 secondes pour mise à jour états auto
#define DISCOVERY_PREFIX "homeassistant"

// Config valeur max sytéme ( ne pas modifier )
// matrices max gérés par systémes
#define MAX_DEVICES 64
// Max zone à gerer
#define MAX 8
// nombre d'elements d'un tableau
#define ARRAY_LEN(a) (sizeof(a)/sizeof((a)[0]))

//*********************************************
//********** AUDIO OUT BUZZER / HP ************
//*********************************************
const char* buzMusic[] = {
  "",
  "MissionImp:d=16,o=6,b=95:32d,32d#,32d,32d#,32d,32d#,32d,32d#,32d,32d,32d#,32e,32f,32f#,32g,g,8p,g,8p,a#,p,c7,p,g,8p,g,8p,f,p,f#,p,g,8p,g,8p,a#,p,c7,p,g,8p,g,8p,f,p,f#,p,a#,g,2d,32p,a#,g,2c#,32p,a#,g,2c,a#5,8c,2p,32p,a#5,g5,2f#,32p,a#5,g5,2f,32p,a#5,g5,2e,d#,8d",
  "StarWars:d=4,o=5,b=45:32p,32f#,32f#,32f#,8b.,8f#.6,32e6,32d#6,32c#6,8b.6,16f#.6,32e6,32d#6,32c#6,8b.6,16f#.6,32e6,32d#6,32e6,8c#.6,32f#,32f#,32f#,8b.,8f#.6,32e6,32d#6,32c#6,8b.6,16f#.6,32e6,32d#6,32c#6,8b.6,16f#.6,32e6,32d#6,32e6,8c#6",
  "Indiana:d=4,o=5,b=250:e,8p,8f,8g,8p,1c6,8p.,d,8p,8e,1f,p.,g,8p,8a,8b,8p,1f6,p,a,8p,8b,2c6,2d6,2e6,e,8p,8f,8g,8p,1c6,p,d6,8p,8e6,1f.6,g,8p,8g,e.6,8p,d6,8p,8g,e.6,8p,d6,8p,8g,f.6,8p,e6,8p,8d6,2c6",
  "PinkPante:d=4,o=6,b=100:8g_5,2a5,8b5,2c,8g_5,8a5,8b5,8c,8f,8e,8a5,8c,8e,2d_,16d,16c,16a5,8g5,1a5,8g_5,2a5,8b5,2c,8g_5,8a5,8b5,8c,8f,8e,8c,8e,8a,1g_,8g_5,2a5,8b5,2c,16g_5,8a5,8b5,8c,8f,8e,8a5,8c,8e,2d_,8d,16c,16a5",
  "AdamsFami:d=4,o=6,b=127:8c,f,8a,f,8c,b5,2g,8f,e,8g,e,8e5,a5,2f,8c,f,8a,f,8c,b5,2g,8f,e,8c,d,8e,1f,8c,8d,8e,8f,1p,8d,8e,8f_,8g,1p,8d,8e,8f_,8g,p,8d,8e,8f_,8g,p,c,8e,1f",
  "TheExo:d=4,o=6,b=160:8e5,8a5,8e5,8b5,8e5,8g5,8a5,8e5,8c,8e5,8d,8e5,8b5,8c,8e5,8a5,8e5,8b5,8e5,8g5,8a5,8e5,8c,8e5,8d,8e5,8b5,8c",
  "The_Simpsons:d=4,o=5,b=160:c.6,e6,f#6,8a6,g.6,e6,c6,8a,8f#,8f#,8f#,2g,8p,8p,8f#,8f#,8f#,8g,a#.,8c6,8c6,8c6,c6",
  "tetris:d=4,o=5,b=160:e6,8b,8c6,8d6,16e6,16d6,8c6,8b,a,8a,8c6,e6,8d6,8c6,b,8b,8c6,d6,e6,c6,a,2a,8p,d6,8f6,a6,8g6,8f6,e6,8e6,8c6,e6,8d6,8c6,b,8b,8c6,d6,e6,c6,a,a",
  "Arkanoid:d=4,o=5,b=140:8g6,16p,16g.6,2a#6,32p,8a6,8g6,8f6,8a6,2g6",
  "mario:d=4,o=5,b=100:16e6,16e6,32p,8e6,16c6,8e6,8g6,8p,8g,8p,8c6,16p,8g,16p,8e,16p,8a,8b,16a#,8a,16g.,16e6,16g6,8a6,16f6,8g6,8e6,16c6,16d6,8b,16p,8c6,16p,8g,16p,8e,16p,8a,8b,16a#,8a,16g.,16e6,16g6,8a6,16f6,8g6,8e6,16c6,16d6,8b,8p,16g6,16f#6,16f6,16d#6,16p,16e6,16p,16g#,16a,16c6,16p,16a,16c6,16d6,8p,16g6,16f#6,16f6,16d#6,16p,16e6,16p,16c7,16p,16c7,16c7,p,16g6,16f#6,16f6,16d#6,16p,16e6,16p,16g#,16a,16c6,16p,16a,16c6,16d6,8p,16d#6,8p,16d6,8p,16c6",
  "Xfiles:d=4,o=5,b=125:e,b,a,b,d6,2b.,1p,e,b,a,b,e6,2b.,1p,g6,f#6,e6,d6,e6,2b.,1p,g6,f#6,e6,d6,f#6,2b.,1p,e,b,a,b,d6,2b.,1p,e,b,a,b,e6,2b.,1p,e6,2b.",
  "AxelF:d=4,o=5,b=125:32p,8g,8p,16a#.,8p,16g,16p,16g,8c6,8g,8f,8g,8p,16d.6,8p,16g,16p,16g,8d#6,8d6,8a#,8g,8d6,8g6,16g,16f,16p,16f,8d,8a#,2g,p,SS,16f6,8d6,8c6,8a#,g,8a#.,16g,16p,16g,8c6,8g,8f,g,8d.6,16g,16p,16g,8d#6,8d6,8a#,8g,8d6,8g6,16g,16f,16p,16f,8d,8a#,2g",
  "PacMan:b=160:32b,32p,32b6,32p,32f#6,32p,32d#6,32p,32b6,32f#6,16p,16d#6,16p,32c6,32p,32c7,32p,32g6,32p,32e6,32p,32c7,32g6,16p,16e6,16p,32b,32p,32b6,32p,32f#6,32p,32d#6,32p,32b6,32f#6,16p,16d#6,16p,32d#6,32e6,32f6,32p,32f6,32f#6,32g6,32p,32g6,32g#6,32a6,32p,32b.6",
  "Dambuste:d=4,o=5,b=63:4f6,8a#6,8f6,8f6,16d#6,16d6,8d#6,8f6,4d6,8f6,8d6,8d6,16c6,16a#,8a,8c6,8a#.,16c6,8d6,8g6,8f.6,16d6,4f6,8c6,8f6,16g6,16a6,8a#6,4a6,4p",
  "Muppets:d=4,o=5,b=250:c6,c6,a,b,8a,b,g,p,c6,c6,a,8b,8a,8p,g.,p,e,e,g,f,8e,f,8c6,8c,8d,e,8e,8e,8p,8e,g,2p,c6,c6,a,b,8a,b,g,p,c6,c6,a,8b,a,g.,p,e,e,g,f,8e,f,8c6,8c,8d,e,8e,d,8d,c",
  "Bond:d=4,o=5,b=80:32p,16c#6,32d#6,32d#6,16d#6,8d#6,16c#6,16c#6,16c#6,16c#6,32e6,32e6,16e6,8e6,16d#6,16d#6,16d#6,16c#6,32d#6,32d#6,16d#6,8d#6,16c#6,16c#6,16c#6,16c#6,32e6,32e6,16e6,8e6,16d#6,16d6,16c#6,16c#7,c.7,16g#6,16f#6,g#.6",
  "TakeOnMe:d=4,o=4,b=160:8f#5,8f#5,8f#5,8d5,8p,8b,8p,8e5,8p,8e5,8p,8e5,8g#5,8g#5,8a5,8b5,8a5,8a5,8a5,8e5,8p,8d5,8p,8f#5,8p,8f#5,8p,8f#5,8e5,8e5,8f#5,8e5,8f#5,8f#5,8f#5,8d5,8p,8b,8p,8e5,8p,8e5,8p,8e5,8g#5,8g#5,8a5,8b5,8a5,8a5,8a5,8e5,8p,8d5,8p,8f#5,8p,8f#5,8p,8f#5,8e5,8e5",
  "A-Team:d=8,o=5,b=125:4d#6,a#,2d#6,16p,g#,4a#,4d#.,p,16g,16a#,d#6,a#,f6,2d#6,16p,c#.6,16c6,16a#,g#.,2a#",
  "TopGun:d=4,o=4,b=31:32p,16c#,16g#,16g#,32f#,32f,32f#,32f,16d#,16d#,32c#,32d#,16f,32d#,32f,16f#,32f,32c#,16f,d#,16c#,16g#,16g#,32f#,32f,32f#,32f,16d#,16d#,32c#,32d#,16f,32d#,32f,16f#,32f,32c#,g#",
  "Smurfs:d=32,o=5,b=200:4c#6,16p,4f#6,p,16c#6,p,8d#6,p,8b,p,4g#,16p,4c#6,p,16a#,p,8f#,p,8a#,p,4g#,4p,g#,p,a#,p,b,p,c6,p,4c#6,16p,4f#6,p,16c#6,p,8d#6,p,8b,p,4g#,16p,4c#6,p,16a#,p,8b,p,8f,p,4f#",
  "Entertainer:d=4,o=5,b=140:8d,8d#,8e,c6,8e,c6,8e,2c.6,8c6,8d6,8d#6,8e6,8c6,8d6,e6,8b,d6,2c6,p,8d,8d#,8e,c6,8e,c6,8e,2c.6,8p,8a,8g,8f#,8a,8c6,e6,8d6,8c6,8a,2d6",
  "Looney:d=4,o=5,b=140:32p,c6,8f6,8e6,8d6,8c6,a.,8c6,8f6,8e6,8d6,8d#6,e.6,8e6,8e6,8c6,8d6,8c6,8e6,8c6,8d6,8a,8c6,8g,8a#,8a,8f",
  "20thCenFox:d=16,o=5,b=140:b,8p,b,b,2b,p,c6,32p,b,32p,c6,32p,b,32p,c6,32p,b,8p,b,b,b,32p,b,32p,b,32p,b,32p,b,32p,b,32p,b,32p,g#,32p,a,32p,b,8p,b,b,2b,4p,8e,8g#,8b,1c#6,8f#,8a,8c#6,1e6,8a,8c#6,8e6,1e6,8b,8g#,8a,2b",
  "GoodBad:d=4,o=5,b=56:32p,32a#,32d#6,32a#,32d#6,8a#.,16f#.,16g#.,d#,32a#,32d#6,32a#,32d#6,8a#.,16f#.,16g#.,c#6,32a#,32d#6,32a#,32d#6,8a#.,16f#.,32f.,32d#.,c#,32a#,32d#6,32a#,32d#6,8a#.,16g#.,d#",
  "BackToTh:d=4,o=6,b=180:2c,8b5,8a5,b5,a5,g5,1a5,p,d,2c,8b5,8a5,b5,a5,g5,1a5"
};

//***************************************

//******************
// variable systemes
//******************

// Constante systémes
const unsigned long synchroNTP=600000;
const unsigned long MAGICEEP=12379025;
const uint32_t MAGICEP=0xAABBCCDD;
const byte EP_VERSION = 1;
const int eeAddress = 64;
const unsigned long _refTime=1514800000;
const unsigned long _refTimeHigh=2081030400;
#define BUFFEEP 280
uint32_t chipID;
//Hard Config  ( sauvé en EEPROM )
struct sHardConfig {
  uint32_t magic;
  byte EPvers;
  bool setup;
  byte maxDisplay;
  byte zoneTime;
  byte maxZonesMsg;
  bool XL;
  bool perso;
  byte ZP[MAX];
  int Offset;
  char TZname[35];
  char nom[20];              // Nom notifheure
  bool btn1;
  bool btn2;
  int typeAudio;
  int typeLED;
  byte matType;              // type de matrice ( MD_MAX72XX::moduleType_t ) , ajouté en 2.0.0
  byte matMark;              // MAT_MARK si matType est valide
  byte cablage;              // ESP8266 : 0 cablage actuel ( CS D8 ) , 1 ancien Notifheure avant V1 ( CS D6 ) , ajouté en 2.0.0
  byte cabMark;              // CAB_MARK si cablage est valide
  char adminPass[21];        // mot de passe /Config , /Upload et OTA ( vide = pas de protection )
  byte secMark;              // SEC_MARK si adminPass est valide
};
#define CAB_MARK 0x5A
#define SEC_MARK 0xC3
#define MAT_MARK 0xA5
sHardConfig hardConfig;

// software config  ( sauvegarde SPIFFS )
struct sConfigSys {
//  bool setup;                // verifie si setup initial ok
  bool config;               // verifie si fichier config existe
  int pauseTime;             // Temps de pause entre chaque animation
  int scrollSpeed;           // vitesse de defliement
  uint8_t intensity;            // Itensité par defaut matrice
  char NTPSERVER[30];        // Adresse NTPserveur
  bool DEBUG;                 // si debug actif
  byte posClock;              //
  char hostName[20];          // nom reseau
  bool broker;                //activation BROKER
  char servbroker[50];          //adresse ip serveur broker
  char userbroker[20];
  char passbroker[20];
  int portbroker;
  int tempobroker;
  bool HA;                     // activation home assistant discovery
  char prefixdiscovery[20];    // prefix discovery pour HA
  bool SEC;
  bool HOR;
  bool LUM;
  bool REV;
  bool DHT;                   // True si affichage DHT demandé sur notif
  byte tempDDHT;              // Tempo Display DHT
  byte timeREV[2];            // Heure reveil
  char msgAlarme[80];         // Message a affiché pour alarme
  char msgMinuteur[80];       // Message a affiché pour fin de minuteur
  bool LED;                   // etat LED
  int LEDINT;                 // Intensité par defaut de la veilleuse
  byte color;                 // couleur par défaut veilleuse
  char charOff;               // caractére / symbole à afficher sur horloge eteinte
  char textnotif[20];         // texte prénotif
  bool ALN;                   // Auto Longueur Notif
  bool box;                    // si urltobox actif
  bool post;                  // Si requete POST else GET
  char URL_Action1[130];
  char URL_Action2[130];
  char URL_Action3[130];
  char URL_Update[130];
  char URL_Data1[100];
  char URL_Data2[100];
  char URL_Data3[100];
  char URL_Dataupd[100];
  bool alDay[8];              // jour alarme
  int fxint;                  // intensité par defaut fx visuel
  byte fxcolor;               //colueur par defaut fx
  char hflag[10];              // flag autorisé pour historique
  int CrTime;
  byte fxCR;                  // fx minuteur par defaut
  byte fxAL;                  // fx Alarme par defaut
  byte fxSoundCR;             // fx Sound Minuteur par defaut
  byte fxSoundAL;             // fx Sound Alarme par defaut
  byte action[2];             // Action pour minuteur / alarme
  int MP3Start;               // numero MP3 à jouer au démarrage
  int MP3Notif;               // numero MP3 a jouer pour notification
  int typeAudio;
  int volumeAudio;             // volume audio par defaut
  int timeAdjust;               // décalage dayLightSaving
  bool btn1;                  // presence btn1
  bool btn2;                  // presence btn2
  float offsetT;                 // offset Température
  float offsetH;                 // offset humidité
  byte clic[6];                 // actions boutons
  bool hoo;
  byte horon[2]; 
  byte horoff[2]; 
  int tempoAutoLum;
  int lumMin;                   // luminosité auto : intensité dans le noir ( 0-15 )
  int lumMax;                   // luminosité auto : intensité en pleine lumiere ( 0-15 )
  int lumRef;                   // luminosité auto : valeur lue ( LUMVAL ) en pleine lumiere
};
sConfigSys configSys;
const size_t capacityMQTT = 1536;   // decouverte Home Assistant ( textes copiés dans le document )
const size_t capacityConfig = 4*JSON_ARRAY_SIZE(2) + JSON_ARRAY_SIZE(6) + 2*JSON_ARRAY_SIZE(8) + JSON_OBJECT_SIZE(150) + 4000;
const size_t capacityHisto =3*JSON_ARRAY_SIZE(10)  + JSON_OBJECT_SIZE(4) + 500;
const char *fileconfig = "/config/config.json";  // fichier config
const char *fileHist = "/config/Historique.json";  // fichier history

//fonctions declarations
bool handleFileRead(String path);
void handleFileUpload();
String getPage();
size_t strlcpy(char *dst, const char *src, size_t size);

//nom upload
File fsUploadFile;

// init network (wifi , broker )
WiFiClient espClient;
WiFiClient htclient;
HTTPClient http;
PubSubClient MQTTclient(espClient);

// Heure : la synchro SNTP tourne en tache de fond ( toutes les heures )
volatile bool ntpSyncEvent = false;   // positionné par le callback SNTP
int currentOffset = OFFSET_VALUE;     // decalage UTC actuel en minutes ( ete/hiver inclus )

//variable pour inversion zone superieur selon module
bool invertUpperZone = false;  // Type ICS ou FC16

// HARDWARE SPI
// afficheur créé dans setup() ( createDisplay ) : la broche CS depend du cablage enregistré en EEPROM
alignas(MD_Parola) static uint8_t parolaMem[sizeof(MD_Parola)];
MD_Parola &P = *reinterpret_cast<MD_Parola*>(parolaMem);

// Declare votre neopixel Ring
Adafruit_NeoPixel ring(LED_COUNT, LEDPIN, NEOTYPELED + NEO_KHZ800);

// init audio
// liaison serie DFPlayer ( mySoftwareSerial , audioSerialBegin ) : voir include/platform.h
DFRobotDFPlayerMini myDFPlayer;  // init player


//  boutons
// créés dans setup uniquement si OPT_BOUTONS ( le constructeur configure la broche )
ClickButton *bouton1 = nullptr;
ClickButton *bouton2 = nullptr;

// init dht
float humidity=0;
bool _hum=false;      // humidité mesurée par le capteur ( pas sur DS18B20 )
float temperature=0;
float heatIndex=0;
float dewPoint=0;
byte per=0;
long int stamp_DHT;
String Modele;

// définition des chaines de stockage pour les zones inf et sup
char msgH[15];
char msgL[15]; // un buffer de 15 caractères au max


//char Notifs[BUF_SIZE];
// variable notif
bool AUDIONOTIF = false;
bool Notif=false;
byte nzofx;
//variable minuteur
bool CR=false;
bool CRStop=false;
int minuteur=0;
// variable reveil
byte notifREV;              // 0 aucune notif , 1 notif led , 2 notif audio , 3 les deux

//variable affichage Zone
byte _spaceChar=1;
int xl=0;
byte _maxDisplayMsg;
byte _maxZones;
byte ZonesWide[MAX];
uint8_t ZWP[MAX];   // zone Wide perso
uint8_t Zones[MAX];
enum {Time_Lo,Time_Up,ZN_1,ZN_2,ZN_3,ZN_4,ZN_5,ZN_6};
uint8_t zoneXL_L,zoneXL_H,zoneTime,zoneMsg;

//variable sys
byte upOpt=0;   // pour mise a jour options
byte upCfg=0;   // pour mise a jour configs
String msgDebug="";
String _pagehtml="index.html";
bool _photocell=false;
bool _dht=false;
String  hostname;
long int _lastSynchro = 0;
long int _startTime=0;
long int _upTime=0;
long lastReconnectAttempt = 0;
String mdnsName;
String topicName;
String idNotif;
bool statebroker=false;
String infoBOX="OK";
bool sendBox=false;
bool ntpOK;
bool netOK;
int netcode;
bool checkntp=false;
// sauvegardes differées ( limite l'usure de la flash )
#define PASS_MASK "********"       // mot de passe MQTT masqué dans /getInfo
bool configDirty=false;          // config.json a enregistrer
uint32_t configDirtyAt=0;
bool histoDirty=false;           // historique a enregistrer
uint32_t histoDirtyAt=0;
#define SAVE_CONFIG_DELAY 5000   // ms apres la derniere modification
#define SAVE_HISTO_DELAY 30000
// synchro NTP manuelle en cours ( non bloquante )
bool manualSync=false;
uint32_t manualSyncStart=0;
// MQTT : topic de disponibilité ( online / offline )
#define TOPIC_AVAIL "/availability"
String availTopic;
bool checknet=false;
bool startSend=true;
String  networkName;
bool espreboot = false;
bool uploadWeb = false;   // /Upload : fichier de l'interface web ( pas de reboot )
bool otaReboot = false;   // fin de mise a jour OTA : redemarrage a faire


// boutons
byte clic=0;
//MP3
int totalMP3=0;
int nMP3_1=0;
//************* Structure notif
struct sNotif {
  char Notif[BUF_SIZE];
  textPosition_t pos;
  byte fxIn;
  byte fxOut;
  uint16_t speed;
  uint16_t pause;
  byte AnIn;
  byte AnOut;
  bool Alert;
  int type;
  uint8_t intensity;
  int cycle;
};

sNotif Notification[MAX];
byte tab_notif=1;
sNotif fxNotif;

//variable notif
int Nz,Sc,Pa,Cyc;
byte Ntype,Fi,Fo,An;
uint8_t LuN;
textPosition_t Npos;
char Nflag;
/*
 * Structure historique
 */
struct sHistNotif {
  char Notif[BUF_SIZE];
  long int date;
  char flag;
};
sHistNotif histNotif[MAX_HIST];


byte indexHist = 0;

const String matrices[]={"PAROLA","GENERIC","ICSTATION","FC16"};
// couleur Led

const uint32_t couleur[]={
  //Couleur RVB
  ring.Color(255, 255, 255),// Blanc
  ring.Color(255,   0,   0), //Rouge
  ring.Color(0,   0,   255), // Bleue
  ring.Color(0, 255,   0), // Vert
  ring.Color(255, 255,   0), // Jaune
  // couleur HSV
  ring.gamma32(ring.ColorHSV(5462, 255, 255)), // Orange
  ring.gamma32(ring.ColorHSV(52000, 255, 255)), // violet
  ring.gamma32(ring.ColorHSV(60080)) // rose
};

enum {White,Red,Blue,Green,Yellow,Orange,Purple,Pink};

struct snotifLed {
  int fx;
  int lum;
  byte color;
  int speed;
  int loop;
};
struct snotifLed notifLed={0,BRIGHTNESS,White,50,1};
const struct snotifLed nofxled={0,0,White,40,0};
const struct snotifLed on={1,100,White,40,1};
const struct snotifLed flash={2,100,White,40,4};
const struct snotifLed breath={3,100,White,50,2};
const struct snotifLed rainbow={4,100,White,50,4};
const struct snotifLed colorWipe={5,100,White,50,2};
const struct snotifLed colorWipeFill={6,100,White,50,1};
const struct snotifLed chaseColor={7,100,White,50,1};

snotifLed FX_led[]={nofxled,on,flash,breath,rainbow,colorWipe,colorWipeFill,chaseColor};

struct snotifAudio {
  int fx;
  int piste;
  byte volume;
  byte nzo;
  bool state;
};
struct snotifAudio notifAudio;

// effet LED en cours ( non bloquant , voir ledFxUpdate )
struct sLedFx {
  bool active;
  byte fx;          // 2 flash , 3 fondu , 4 arc en ciel , 5 balayage , 6 remplissage , 7 chenillard
  byte color;
  int lum;          // intensité 0-100
  int speed;        // ms entre deux etapes
  int loops;        // nombre de repetitions
  int loop;         // repetition en cours
  int step;         // etape en cours
  uint32_t last;    // millis() de la derniere etape
  uint32_t hue;     // arc en ciel
  int fade;         // arc en ciel
};
sLedFx ledFx = {false,0,0,0,0,0,0,0,0,0,0};
//const struct snotifAudio audioBuz={};

//******** fx *******
textEffect_t  effect[] =
{
  PA_PRINT,
  PA_SCROLL_LEFT,
  PA_SCROLL_UP_LEFT,
  PA_SCROLL_DOWN_LEFT,
  PA_SCROLL_UP,
  PA_GROW_UP,
  PA_SCAN_HORIZ,
  PA_BLINDS,
  PA_WIPE,
  PA_SCAN_VERTX,
  PA_SLICE,
  PA_FADE,
  PA_OPENING_CURSOR,
  PA_NO_EFFECT,
  PA_SPRITE,
  PA_CLOSING,
  PA_SCAN_VERT,
  PA_WIPE_CURSOR,
  PA_SCAN_HORIZX,
  PA_DISSOLVE,
  PA_MESH,
  PA_OPENING,
  PA_CLOSING_CURSOR,
  PA_GROW_DOWN,
  PA_SCROLL_DOWN,
  PA_SCROLL_DOWN_RIGHT,
  PA_SCROLL_UP_RIGHT,
  PA_SCROLL_RIGHT,
  PA_RANDOM,
};


//** service WEB
WebServerType server(80);         // serveur WEB sur port 80
//WebSocketsServer webSocket = WebSocketsServer(81);

//*****************************************
// UTF8 - Ascii etendu
//*****************************************
uint8_t utf8Ascii(uint8_t ascii)
// Convert a single Character from UTF8 to Extended ASCII according to ISO 8859-1,
// also called ISO Latin-1. Codes 128-159 contain the Microsoft Windows Latin-1
// extended characters:
// - codes 0..127 are identical in ASCII and UTF-8
// - codes 160..191 in ISO-8859-1 and Windows-1252 are two-byte characters in UTF-8
//                 + 0xC2 then second byte identical to the extended ASCII code.
// - codes 192..255 in ISO-8859-1 and Windows-1252 are two-byte characters in UTF-8
//                 + 0xC3 then second byte differs only in the first two bits to extended ASCII code.
// - codes 128..159 in Windows-1252 are different, but usually only the €-symbol will be needed from this range.
//                 + The euro symbol is 0x80 in Windows-1252, 0xa4 in ISO-8859-15, and 0xe2 0x82 0xac in UTF-8.
//
// Modified from original code at http://playground.arduino.cc/Main/Utf8ascii
// Extended ASCII encoding should match the characters at http://www.ascii-code.com/
//
// Return "0" if a byte has to be ignored.
{
  static uint8_t cPrev;
  uint8_t c = '\0';

  if (ascii < 0x7f)   // Standard ASCII-set 0..0x7F, no conversion
  {
    cPrev = '\0';
    c = ascii;
  }
  else
  {
    switch (cPrev)  // Conversion depending on preceding UTF8-character
    {
    case 0xC2: c = ascii;  break;
    case 0xC3: c = ascii | 0xC0;  break;
    case 0x82: if (ascii==0xAC )   c = 0x80; // Euro symbol special case

    }
    cPrev = ascii;   // save last char
  }

  return(c);
}



void utf8Ascii(char* s)
// In place conversion UTF-8 string to Extended ASCII
// The extended ASCII string is always shorter.
{
  uint8_t c;
  char *cp = s;

  while (*s != '\0')
  {
    c = utf8Ascii(*s++);
    if (c != '\0')
      *cp++ = c;
  }
  *cp = '\0';   // terminate the new string
}

// *****************************
// ANIMATION
// SPRITE DEFINITION (PAC MAn )
// *****************************
// Sprite Definitions
const uint8_t F_PMAN1 = 6;
const uint8_t W_PMAN1 = 8;
const uint8_t PROGMEM pacman1[F_PMAN1 * W_PMAN1] =  // gobbling pacman animation
{
  0x00, 0x81, 0xc3, 0xe7, 0xff, 0x7e, 0x7e, 0x3c,
  0x00, 0x42, 0xe7, 0xe7, 0xff, 0xff, 0x7e, 0x3c,
  0x24, 0x66, 0xe7, 0xff, 0xff, 0xff, 0x7e, 0x3c,
  0x3c, 0x7e, 0xff, 0xff, 0xff, 0xff, 0x7e, 0x3c,
  0x24, 0x66, 0xe7, 0xff, 0xff, 0xff, 0x7e, 0x3c,
  0x00, 0x42, 0xe7, 0xe7, 0xff, 0xff, 0x7e, 0x3c,
};

const uint8_t F_PMAN2 = 6;
const uint8_t W_PMAN2 = 18;
const uint8_t PROGMEM pacman2[F_PMAN2 * W_PMAN2] =  // ghost pursued by a pacman
{
  0x00, 0x81, 0xc3, 0xe7, 0xff, 0x7e, 0x7e, 0x3c, 0x00, 0x00, 0x00, 0xfe, 0x7b, 0xf3, 0x7f, 0xfb, 0x73, 0xfe,
  0x00, 0x42, 0xe7, 0xe7, 0xff, 0xff, 0x7e, 0x3c, 0x00, 0x00, 0x00, 0xfe, 0x7b, 0xf3, 0x7f, 0xfb, 0x73, 0xfe,
  0x24, 0x66, 0xe7, 0xff, 0xff, 0xff, 0x7e, 0x3c, 0x00, 0x00, 0x00, 0xfe, 0x7b, 0xf3, 0x7f, 0xfb, 0x73, 0xfe,
  0x3c, 0x7e, 0xff, 0xff, 0xff, 0xff, 0x7e, 0x3c, 0x00, 0x00, 0x00, 0xfe, 0x7b, 0xf3, 0x7f, 0xfb, 0x73, 0xfe,
  0x24, 0x66, 0xe7, 0xff, 0xff, 0xff, 0x7e, 0x3c, 0x00, 0x00, 0x00, 0xfe, 0x7b, 0xf3, 0x7f, 0xfb, 0x73, 0xfe,
  0x00, 0x42, 0xe7, 0xe7, 0xff, 0xff, 0x7e, 0x3c, 0x00, 0x00, 0x00, 0xfe, 0x7b, 0xf3, 0x7f, 0xfb, 0x73, 0xfe,
};

const uint8_t F_WAVE = 14;
const uint8_t W_WAVE = 14;
const uint8_t PROGMEM wave[F_WAVE * W_WAVE] =  // triangular wave / worm
{
  0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x40, 0x20, 0x10,
  0x10, 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x40, 0x20,
  0x20, 0x10, 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x40,
  0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80,
  0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40,
  0x40, 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20,
  0x20, 0x40, 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08, 0x10,
  0x10, 0x20, 0x40, 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08,
  0x08, 0x10, 0x20, 0x40, 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01, 0x02, 0x04,
  0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01, 0x02,
  0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01,
  0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02,
  0x02, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x40, 0x20, 0x10, 0x08, 0x04,
  0x04, 0x02, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x40, 0x20, 0x10, 0x08,
};

const uint8_t F_ROLL1 = 4;
const uint8_t W_ROLL1 = 8;
const uint8_t PROGMEM roll1[F_ROLL1 * W_ROLL1] =  // rolling square
{
  0xff, 0x8f, 0x8f, 0x8f, 0x81, 0x81, 0x81, 0xff,
  0xff, 0xf1, 0xf1, 0xf1, 0x81, 0x81, 0x81, 0xff,
  0xff, 0x81, 0x81, 0x81, 0xf1, 0xf1, 0xf1, 0xff,
  0xff, 0x81, 0x81, 0x81, 0x8f, 0x8f, 0x8f, 0xff,
};

const uint8_t F_ROLL2 = 4;
const uint8_t W_ROLL2 = 8;
const uint8_t PROGMEM roll2[F_ROLL2 * W_ROLL2] =  // rolling octagon
{
  0x3c, 0x4e, 0x8f, 0x8f, 0x81, 0x81, 0x42, 0x3c,
  0x3c, 0x72, 0xf1, 0xf1, 0x81, 0x81, 0x42, 0x3c,
  0x3c, 0x42, 0x81, 0x81, 0xf1, 0xf1, 0x72, 0x3c,
  0x3c, 0x42, 0x81, 0x81, 0x8f, 0x8f, 0x4e, 0x3c,
};

const uint8_t F_LINES = 3;
const uint8_t W_LINES = 8;
const uint8_t PROGMEM lines[F_LINES * W_LINES] =  // spaced lines
{
  0xff, 0xff, 0xff, 0x00, 0x00, 0xff, 0x00, 0x00,
  0xff, 0xff, 0x00, 0xff, 0x00, 0x00, 0xff, 0x00,
  0xff, 0xff, 0x00, 0x00, 0xff, 0x00, 0x00, 0xff,
};

const uint8_t F_ARROW1 = 3;
const uint8_t W_ARROW1 = 10;
const uint8_t PROGMEM arrow1[F_ARROW1 * W_ARROW1] =  // arrow fading to center
{
  0x18, 0x3c, 0x7e, 0xff, 0x7e, 0x00, 0x00, 0x3c, 0x00, 0x00,
  0x18, 0x3c, 0x7e, 0xff, 0x00, 0x7e, 0x00, 0x00, 0x18, 0x00,
  0x18, 0x3c, 0x7e, 0xff, 0x00, 0x00, 0x3c, 0x00, 0x00, 0x18,
};

const uint8_t F_ARROW2 = 3;
const uint8_t W_ARROW2 = 9;
const uint8_t PROGMEM arrow2[F_ARROW2 * W_ARROW2] =  // arrow fading to outside
{
  0x18, 0x3c, 0x7e, 0xe7, 0x00, 0x00, 0xc3, 0x00, 0x00,
  0x18, 0x3c, 0x7e, 0xe7, 0xe7, 0x00, 0x00, 0x81, 0x00,
  0x18, 0x3c, 0x7e, 0xe7, 0x00, 0xc3, 0x00, 0x00, 0x81,
};

const uint8_t F_SAILBOAT = 1;
const uint8_t W_SAILBOAT = 11;
const uint8_t PROGMEM sailboat[F_SAILBOAT * W_SAILBOAT] =  // sail boat
{
  0x10, 0x30, 0x58, 0x94, 0x92, 0x9f, 0x92, 0x94, 0x98, 0x50, 0x30,
};

const uint8_t F_STEAMBOAT = 2;
const uint8_t W_STEAMBOAT = 11;
const uint8_t PROGMEM steamboat[F_STEAMBOAT * W_STEAMBOAT] =  // steam boat
{
  0x10, 0x30, 0x50, 0x9c, 0x9e, 0x90, 0x91, 0x9c, 0x9d, 0x90, 0x71,
  0x10, 0x30, 0x50, 0x9c, 0x9c, 0x91, 0x90, 0x9d, 0x9e, 0x91, 0x70,
};

const uint8_t F_HEART = 5;
const uint8_t W_HEART = 9;
const uint8_t PROGMEM heart[F_HEART * W_HEART] =  // beating heart
{
  0x0e, 0x11, 0x21, 0x42, 0x84, 0x42, 0x21, 0x11, 0x0e,
  0x0e, 0x1f, 0x33, 0x66, 0xcc, 0x66, 0x33, 0x1f, 0x0e,
  0x0e, 0x1f, 0x3f, 0x7e, 0xfc, 0x7e, 0x3f, 0x1f, 0x0e,
  0x0e, 0x1f, 0x33, 0x66, 0xcc, 0x66, 0x33, 0x1f, 0x0e,
  0x0e, 0x11, 0x21, 0x42, 0x84, 0x42, 0x21, 0x11, 0x0e,
};

const uint8_t F_INVADER = 2;
const uint8_t W_INVADER = 10;
const uint8_t PROGMEM invader[F_INVADER * W_INVADER] =  // space invader
{
  0x0e, 0x98, 0x7d, 0x36, 0x3c, 0x3c, 0x36, 0x7d, 0x98, 0x0e,
  0x70, 0x18, 0x7d, 0xb6, 0x3c, 0x3c, 0xb6, 0x7d, 0x18, 0x70,
};

const uint8_t F_ROCKET = 2;
const uint8_t W_ROCKET = 11;
const uint8_t PROGMEM rocket[F_ROCKET * W_ROCKET] =  // rocket
{
  0x18, 0x24, 0x42, 0x81, 0x99, 0x18, 0x99, 0x18, 0xa5, 0x5a, 0x81,
  0x18, 0x24, 0x42, 0x81, 0x18, 0x99, 0x18, 0x99, 0x24, 0x42, 0x99,
};

const uint8_t F_FBALL = 2;
const uint8_t W_FBALL = 11;
const uint8_t PROGMEM fireball[F_FBALL * W_FBALL] =  // fireball
{
  0x7e, 0xab, 0x54, 0x28, 0x52, 0x24, 0x40, 0x18, 0x04, 0x10, 0x08,
  0x7e, 0xd5, 0x2a, 0x14, 0x24, 0x0a, 0x30, 0x04, 0x28, 0x08, 0x10,
};

const uint8_t F_CHEVRON = 1;
const uint8_t W_CHEVRON = 9;
const uint8_t PROGMEM chevron[F_CHEVRON * W_CHEVRON] =  // chevron
{
  0x18, 0x3c, 0x66, 0xc3, 0x99, 0x3c, 0x66, 0xc3, 0x81,
};

const uint8_t F_WALKER = 5;
const uint8_t W_WALKER = 7;
const uint8_t PROGMEM walker[F_WALKER * W_WALKER] =  // walking man
{
    0x00, 0x48, 0x77, 0x1f, 0x1c, 0x94, 0x68,
    0x00, 0x90, 0xee, 0x3e, 0x38, 0x28, 0xd0,
    0x00, 0x00, 0xae, 0xfe, 0x38, 0x28, 0x40,
    0x00, 0x00, 0x2e, 0xbe, 0xf8, 0x00, 0x00,
    0x00, 0x10, 0x6e, 0x3e, 0xb8, 0xe8, 0x00,
};

struct
{
  const uint8_t *data;
  uint8_t width;
  uint8_t frames;
}
sprite[] =
{
  { pacman1, W_PMAN1, F_PMAN1 },
  { arrow1, W_ARROW1, F_ARROW1 },
  { roll1, W_ROLL1, F_ROLL1 },
  { walker, W_WALKER, F_WALKER },
  { invader, W_INVADER, F_INVADER },
  { chevron, W_CHEVRON, F_CHEVRON },
  { heart, W_HEART, F_HEART },
  { steamboat, W_STEAMBOAT, F_STEAMBOAT },
  { sailboat, W_SAILBOAT, F_SAILBOAT },
  { fireball, W_FBALL, F_FBALL },
  { rocket, W_ROCKET, F_ROCKET },
  { lines, W_LINES, F_LINES },
  { wave, W_WAVE, F_WAVE },
  { pacman2, W_PMAN2, F_PMAN2 },
  { arrow2, W_ARROW2, F_ARROW2 },
  { roll2, W_ROLL2, F_ROLL2 }
};



 //void setType() {MD_MAX72XX::setModuleType(HARDWARE_TYPE);}
/*************************
* * *lecture eeprom * * *
*************************/
void debugEeprom(bool rEp=true) {
  DBG("taille structure EEPROM :"+String(sizeof(hardConfig)));
  if (rEp) {
    DBG("test lecture eeprom");
  EEPROM.begin(BUFFEEP);
  EEPROM.get( eeAddress, hardConfig);
  EEPROM.end();
} else DBG("test lecture structure hardonfig");
  DBG("************************************");
  DBG("Configuration EEprom");
  DBG("Magic Number constante :"+String(MAGICEP));
  DBG("Magic Number = "+String( hardConfig.magic));
  DBG("Version EEProm  = "+String( hardConfig.EPvers));
  DBG("Mode XL  = "+String( hardConfig.XL));
  DBG("Mode maxDisplay  = "  +String( hardConfig.maxDisplay));
  DBG("Mode perso  = "+String( hardConfig.perso));
  DBG("Mode zoneTime  = "+String( hardConfig.zoneTime));
  DBG("Mode maxZonesMsg  = "+String( hardConfig.maxZonesMsg));
  DBG("Mode Setup  = "+String( hardConfig.setup));
  for (int i=0;i<MAX;i++) {
    DBG("Mode ZP-"+String(i)+" = "+String(hardConfig.ZP[i]));
  }
  DBG("Nom  = "+String(hardConfig.nom));
  DBG("Nom TZ  = "+String(hardConfig.TZname));
  DBG("offset TZ = "+String(hardConfig.Offset));
  DBG("BTN1 = "+String(hardConfig.btn1));
  DBG("BTN2 = "+String(hardConfig.btn2));
  DBG("Type Audio = "+String(hardConfig.typeAudio));
  DBG("Type LED = "+String(hardConfig.typeLED));
  DBG("************************************");
}

void writeEEPROM() {
  EEPROM.begin(BUFFEEP);
 hardConfig.magic=MAGICEP;
 hardConfig.EPvers=EP_VERSION;
 EEPROM.put(eeAddress,hardConfig);
 EEPROM.commit();
 EEPROM.end();
}


void readEConfig(bool reset=false) {

EEPROM.begin(BUFFEEP);
bool err=false;
bool writeOK=false;
EEPROM.get( eeAddress, hardConfig);
if (hardConfig.magic != MAGICEP) err=true;
else err=false;
if (reset) err=true;
if (err) {
  writeOK=true;
  DBG("Pas de configuration enregistrement par défaut");
 hardConfig.maxDisplay=TAILLENOTIF;
 hardConfig.zoneTime=TAILLECLOCK;
 hardConfig.maxZonesMsg=NBZONE_SUP;
 hardConfig.XL=MODEXL;
 hardConfig.perso=false;
 for (int i=0;i<MAX;i++) {
 hardConfig.ZP[i]=i;
 }
 
 strlcpy(hardConfig.nom,"New",sizeof(hardConfig.nom));
 strlcpy(hardConfig.TZname,TZNAME,sizeof(hardConfig.TZname));
 hardConfig.Offset=OFFSET_VALUE;
 hardConfig.setup=false;
 hardConfig.btn1=BOUTON1;
 hardConfig.btn2=BOUTON2;
 hardConfig.typeAudio=AUDIO_OUT;
 hardConfig.typeLED=LED_OUT;
 hardConfig.matType=HARDWARE_TYPE;
 hardConfig.matMark=MAT_MARK;
 hardConfig.cablage=CABLAGE_V0;
 hardConfig.cabMark=CAB_MARK;
 hardConfig.adminPass[0]=0;
 hardConfig.secMark=SEC_MARK;
}
// mise a jour depuis une version sans mot de passe en EEPROM : pas de protection
if (hardConfig.secMark != SEC_MARK) {
  hardConfig.adminPass[0]=0;
  hardConfig.secMark=SEC_MARK;
  writeOK=true;
}
hardConfig.adminPass[sizeof(hardConfig.adminPass)-1]=0;
// mise a jour depuis une version sans cablage en EEPROM : valeur de pins.h
if (hardConfig.cabMark != CAB_MARK || hardConfig.cablage > 1) {
  hardConfig.cablage=CABLAGE_V0;
  hardConfig.cabMark=CAB_MARK;
  writeOK=true;
}
// mise a jour depuis une version sans type de matrice en EEPROM : valeur de pins.h
if (hardConfig.matMark != MAT_MARK || hardConfig.matType > MD_MAX72XX::DR1CR1RR1_HW) {
  hardConfig.matType=HARDWARE_TYPE;
  hardConfig.matMark=MAT_MARK;
  writeOK=true;
}
/*
if (hardConfig.EPvers<2) {
  writeOK=true;

}
*/
debugEeprom(false);
EEPROM.end();



if (writeOK) writeEEPROM();

//verif ecriture

debugEeprom();
}

//lecture fichier Historique
String loadHisto(const char *fileHist, sHistNotif *histo ) {
String info;
info="H:ok";
  File file = LittleFS.open(fileHist, "r");
   if (!file) {
     info="H:err";
   }
   DynamicJsonDocument docHisto(capacityHisto);
   DeserializationError err = deserializeJson(docHisto, file);
   if (err) {
      info="H:new";
     }
// lecture fichier historique - si n'existe pas valeur par default

   JsonArray notif = docHisto["notif"];
   JsonArray stamp = docHisto["date"];
   JsonArray flag = docHisto["flag"];
   int index = notif.size();
   if (index > MAX_HIST) index = MAX_HIST;  // fichier trop long : on ignore le surplus

   for (int i=0;i<index;i++) {
   strlcpy(histo[i].Notif,notif[i] ,sizeof(histo[i].Notif) );
   histo[i].date=stamp[i];
   histo[i].flag=flag[i];
  }
   indexHist=index;
return info;
}


String createHisto ( sHistNotif *histo ) {
  String json;
  DynamicJsonDocument docHisto(capacityHisto);
  docHisto["index"]=indexHist;
  JsonArray docNotif = docHisto.createNestedArray("notif");
  JsonArray docDate = docHisto.createNestedArray("date");
  JsonArray docFlag = docHisto.createNestedArray("flag");
  for (int i=0;i<indexHist;i++) {
  docNotif.add(histo[i].Notif);

  docDate.add(histo[i].date);

  docFlag.add(histo[i].flag);
}
  // envoie config json
  serializeJsonPretty(docHisto,json);
  return json;
}
void saveHisto(const char *fileHist,String json) {
  File  f = LittleFS.open(fileHist, "w");
  if (!f) {
    Serial.println("Erreur ecriture fichier historique");
    return;
   }
   f.print(json);  // sauvegarde de la chaine
   f.close();
}

// gestion Historique
void addHisto(String msg,int NZO,char flag) {
  if (indexHist>0) {
    //decalege tableau si plus dun enregistrement
    // le dernier element (MAX_HIST-1) est ecrasé si l'historique est plein
    int last = (indexHist < MAX_HIST) ? indexHist : MAX_HIST-1;
    for (int i=last;i>0;i--)
    {
      memcpy( histNotif[i].Notif,histNotif[i-1].Notif, sizeof(histNotif[i].Notif) );
      histNotif[i].date=histNotif[i-1].date;
      histNotif[i].flag=histNotif[i-1].flag;
    }
  }
  //ajout enregistrement sur index en cours
  msg.toCharArray( histNotif[0].Notif,BUF_SIZE);
  histNotif[0].date=now();
  histNotif[0].flag=flag;
  // test index
  if (indexHist < MAX_HIST) indexHist++;
  // enregistrement differé ( regroupe les notifications rapprochées )
  histoDirty=true;
  histoDirtyAt=millis();
}

bool checkFlag(char F) {
  String flags=configSys.hflag;
  if ( flags.indexOf(F)<0) return false;
  else return true;
}

// JSON
// load config JSON Suystem
void loadConfigSys(const char *fileconfig, sConfigSys  &config) {
   //Init buffer json config
//const size_t capacityConfig = 2*JSON_ARRAY_SIZE(3) + JSON_OBJECT_SIZE(41) + 1500;
  // Open file config
  File file = LittleFS.open(fileconfig, "r");
   if (!file) {
     msgDebug+="Fonction load : Fichier Config absent ---";
     //InfoDebugtInit=InfoDebugtInit+" Fichier config  absent -";
     //if (configSys.DEBUG) Serial.println("Fichier Config absent");
    }
  DynamicJsonDocument docConfig(capacityConfig);
  DeserializationError err = deserializeJson(docConfig, file);
  if (err) {
      msgDebug+="deserializeJson() failed: ";
      msgDebug+=err.c_str();
    }

  // Initialisation des variables systémes pour configuration , si non présente valeur par defaut affecté
  strlcpy(config.NTPSERVER,docConfig["NTPSERVER"] | "pool.ntp.org",sizeof(config.NTPSERVER));
  strlcpy(config.hostName,docConfig["SUFFIXEHOST"] | "notifXL",sizeof(config.hostName));
  strlcpy(config.msgAlarme,docConfig["MSGALARM"] | TXTALARM,sizeof(config.msgAlarme));
  strlcpy(config.msgMinuteur,docConfig["MSGMINUT"] | TXTMINUT,sizeof(config.msgMinuteur));
  strlcpy(config.hflag,docConfig["HFLAG"] | HF,sizeof(config.hflag));
  //config.timeZone = docConfig["TIMEZONE"] | UTC;
  config.config = docConfig["CONFIG"] | false;
  config.broker = docConfig["BROKER"] | BROKER_VALID;
  strlcpy(config.servbroker,docConfig["SRVBROKER"] | BROKER_IP,sizeof(config.servbroker));
  strlcpy(config.userbroker,docConfig["UBROKER"] | USERBROKER,sizeof(config.userbroker));
  strlcpy(config.passbroker,docConfig["PBROKER"] | PASSBROKER,sizeof(config.passbroker));
  strlcpy(config.prefixdiscovery,docConfig["PREFIXHA"] | DISCOVERY_PREFIX,sizeof(config.prefixdiscovery));
  config.HA=docConfig["HA"] | false;
  config.portbroker=docConfig["PORTBROKER"] | PORT_BROKER;
  config.tempobroker=docConfig["TEMPOBROKER"] | TEMPO_BROKER;
  config.DEBUG = docConfig["DEBUG"] | DEBUG_DEF;
  config.pauseTime=docConfig["PAUSE"] | PAUSE_TIME;
  config.scrollSpeed=docConfig["SPEED"] | SCROLL_SPEED;
  config.intensity=docConfig["INTENSITY"] | 2;
  config.SEC=docConfig["SEC"] | true;
  config.HOR=docConfig["HOR"] | true;
  config.LUM=docConfig["LUM"] | true;
  config.REV=docConfig["REV"] | false;
  config.DHT=docConfig["DDHT"] | false;
  config.offsetT=docConfig["OFT"]| 0.0;
  config.offsetH=docConfig["OFH"] | 0.0;
  config.tempDDHT=docConfig["TEMPDDHT"] | TEMPODDHT;
  config.timeREV[0]=docConfig["TIMEREV"][0] | 7;
  config.timeREV[1]=docConfig["TIMEREV"][1] | 0;
  config.alDay[0]=docConfig["ALDAY"][0] | false;
  config.alDay[1]=docConfig["ALDAY"][1] | false;
  config.alDay[2]=docConfig["ALDAY"][2] | true;
  config.alDay[3]=docConfig["ALDAY"][3] | true;
  config.alDay[4]=docConfig["ALDAY"][4] | true;
  config.alDay[5]=docConfig["ALDAY"][5] | true;
  config.alDay[6]=docConfig["ALDAY"][6] | true;
  config.alDay[7]=docConfig["ALDAY"][7] | false;
  config.charOff=docConfig["CHAROFF"] | ' ';
  config.timeAdjust=docConfig["TIMEADJUST"] | OFFSET_ADJUST;
  strlcpy(config.textnotif,docConfig["TEXTNOTIF"] | "Notif",sizeof(config.textnotif));
  config.ALN=docConfig["ALN"] | true;
  config.CrTime=docConfig["CRTIME"] | 5;
  config.fxCR=docConfig["CRFX"] | 0;
  config.fxAL=docConfig["ALFX"] | 0;
  config.fxSoundCR=docConfig["CRFXSOUND"] | 0;
  config.fxSoundAL=docConfig["ALFXSOUND"] | 0;
  config.fxint=docConfig["FXINT"] | 100;
  config.fxcolor=docConfig["FXCOLOR"] | 0;
  config.MP3Start=docConfig["MP3START"] | _MP3START;
  config.MP3Notif=docConfig["MP3NOTIF"] | _MP3NOTIF;
  config.horon[0]=docConfig["HORON"][0] | 6;
  config.horon[1]=docConfig["HORON"][1] | 0;
  config.horoff[0]=docConfig["HOROFF"][0] | 22;
  config.horoff[1]=docConfig["HOROFF"][1] | 0;
  config.volumeAudio=docConfig["VOLUME"] | VOLUME ;
  config.hoo=docConfig["HOO"] | false;
  config.LED=docConfig["LED"] | false;
  config.LEDINT=docConfig["LEDINT"]|BRIGHTNESS;
  config.color=docConfig["COLOR"]| 0;
  config.clic[0] = docConfig["btnclic"][0] | 1;
  config.clic[1] = docConfig["btnclic"][1] | 2;
  config.clic[2] = docConfig["btnclic"][2] | 3;
  config.clic[3]= docConfig["btnclic"][3] | 6;
  config.clic[4] = docConfig["btnclic"][4] | 7;
  config.clic[5] = docConfig["btnclic"][5] | 4;
  config.box=docConfig["BOX"] | false;
  config.post=docConfig["POST"] | false;
  strlcpy(config.URL_Action1, docConfig["URL_ACT1"] | "N/A", sizeof(config.URL_Action1));
  strlcpy(config.URL_Data1, docConfig["URL_DATA1"] | "{}", sizeof(config.URL_Data1));
  strlcpy(config.URL_Action2, docConfig["URL_ACT2"] | "N/A", sizeof(config.URL_Action2));
  strlcpy(config.URL_Data2, docConfig["URL_DATA2"] | "{}", sizeof(config.URL_Data2));
  strlcpy(config.URL_Action3, docConfig["URL_ACT3"] | "N/A", sizeof(config.URL_Action3));
  strlcpy(config.URL_Data3, docConfig["URL_DATA3"] | "{}", sizeof(config.URL_Data3));
  strlcpy(config.URL_Update, docConfig["URL_UPD"] | "N/A", sizeof(config.URL_Update));
  strlcpy(config.URL_Dataupd, docConfig["URL_DATAUPD"] | "{}", sizeof(config.URL_Dataupd));
  config.action[0] = docConfig["ACTION"][0] | 0;
  config.action[1] = docConfig["ACTION"][1] | 0;
  config.tempoAutoLum = docConfig["TEMPOAUTOLUM"] | 20;
  config.lumMin = constrain(docConfig["LUMMIN"] | 0,0,15);
  config.lumMax = constrain(docConfig["LUMMAX"] | 15,0,15);
  config.lumRef = constrain(docConfig["LUMREF"] | 1023,20,1023);
  file.close();

} // fin fonction loadconfig

// forWeb : version envoyée par /getInfo ( mot de passe MQTT masqué )
String createJson(sConfigSys  &config,bool flagCreate=false,bool forWeb=false) {
  String json;

  //const size_t capacityConfig = 2*JSON_ARRAY_SIZE(3) + JSON_OBJECT_SIZE(41) + 1500;
  DynamicJsonDocument docConfig(capacityConfig);
  docConfig["HARDWARE"]=_HARDWARE;
  if (flagCreate) docConfig["CONFIG"]=true;
  else docConfig["CONFIG"]=config.config;
  docConfig["NOM"]=hardConfig.nom;
  docConfig["SEC"]=config.SEC;
  docConfig["HOR"]=config.HOR;
  docConfig["LUM"]=config.LUM;
  docConfig["REV"]=config.REV;
  docConfig["DDHT"]=config.DHT;
  docConfig["TEMPDDHT"]=config.tempDDHT;
  docConfig["MSGALARM"]=config.msgAlarme;
  docConfig["MSGMINUT"]=config.msgMinuteur;
  docConfig["HFLAG"]=config.hflag;
  JsonArray doctime = docConfig.createNestedArray("TIMEREV");
  doctime.add(config.timeREV[0]);
  doctime.add(config.timeREV[1]);
  docConfig["NTPSERVER"]=config.NTPSERVER;
  docConfig["SUFFIXEHOST"]=config.hostName;
  // decalage reel actuel ( heure d'ete incluse ) si heure synchronisée
  docConfig["TZOFFSET"]= ntpOK ? currentOffset : hardConfig.Offset;
  docConfig["TIMEADJUST"]=config.timeAdjust;
  docConfig["IDNOTIF"]=idNotif;
  JsonArray dochon = docConfig.createNestedArray("HORON");
  dochon.add(config.horon[0]);
  dochon.add(config.horon[1]);
  JsonArray dochoff = docConfig.createNestedArray("HOROFF");
  dochoff.add(config.horoff[0]);
  dochoff.add(config.horoff[1]);
  docConfig["HOO"]=config.hoo;
  docConfig["TEMPOAUTOLUM"]=config.tempoAutoLum;
  docConfig["LUMMIN"]=config.lumMin;
  docConfig["LUMMAX"]=config.lumMax;
  docConfig["LUMREF"]=config.lumRef;
  //docConfig["DST"]=hardConfig.DST;
  docConfig["TZNAME"]=hardConfig.TZname;
  docConfig["DEBUG"]=config.DEBUG;
  docConfig["SPEED"] =config.scrollSpeed;
  docConfig["PAUSE"] =config.pauseTime;
  docConfig["INTENSITY"]=config.intensity;
  docConfig["CHAROFF"]=config.charOff;
  docConfig["TEXTNOTIF"]=config.textnotif;
  docConfig["ALN"]=config.ALN;
  //info systeme
  docConfig["MEMOJSON"]=docConfig.memoryUsage();
  docConfig["VERSION"]=_VERSION;
  docConfig["ESP"]=espType;
  docConfig["PLATFORM"]=platformChipInfo();
  docConfig["HEAP"]=ESP.getFreeHeap();
  docConfig["MAC"]=WiFi.macAddress();
  docConfig["RSSI"] = String(WiFi.RSSI())+" dBm";
  docConfig["SSID"] = WiFi.SSID();
  docConfig["CHANNEL"] = WiFi.channel();
  docConfig["BSSID"] =WiFi.BSSIDstr();
  docConfig["IP"] =WiFi.localIP().toString();
  docConfig["HOSTNAME"] = platformGetHostname();
  docConfig["MDNS"]=mdnsName+".local";
  docConfig["DNS"] = WiFi.dnsIP().toString();
  docConfig["DNS2"] =  WiFi.dnsIP(1).toString();
  docConfig["PASSERELLE"] = WiFi.gatewayIP().toString();
  docConfig["MASQUE"] = WiFi.subnetMask().toString();
  //options
  docConfig["PHOTOCELL"] = _photocell;
  docConfig["LUMVAL"] = OPT_PHOTOCELL ? platformAnalogRead(PINAUTO_LUM) : -1;   // valeur brute 0-1023 ( diagnostic )
  docConfig["TYPEAUDIO"] = hardConfig.typeAudio;
  docConfig["VOLUME"] = config.volumeAudio;
  docConfig["MP3START"]=config.MP3Start;
  docConfig["MP3NOTIF"]=config.MP3Notif;
  docConfig["TOTALMP3"]=totalMP3;
  docConfig["MP3_1"]=nMP3_1;
  docConfig["TYPELED"] = hardConfig.typeLED;
  docConfig["LED"]=config.LED;
  docConfig["LEDINT"]=config.LEDINT;
  docConfig["COLOR"]=config.color;
  //temps
  _upTime=now()-_startTime;
  docConfig["STARTTIME"]=_startTime;
  docConfig["UPTIME"]=_upTime;
  docConfig["LASTSYNCHRO"]=_lastSynchro;
  docConfig["DATE"]=now();
  //DHT
  GetTemp();
  docConfig["DHT"] = _dht;
  docConfig["TEMP"]= temperature;
  docConfig["HUM"]= humidity;
  docConfig["HI"]=heatIndex;
  docConfig["ROSE"]=dewPoint;
  docConfig["PER"]=per;
  docConfig["STAMPDHT"]=stamp_DHT;
  docConfig["DHTMODEL"]=Modele;
  docConfig["DHTSTATUS"]= homeStatus();
  // options materiel installées ( include/pins.h )
  docConfig["OPT_SORTIE"]= (bool)OPT_SORTIE;
  docConfig["OPT_AUDIO"]= (bool)OPT_AUDIO;
  docConfig["OPT_HOME"]= (bool)OPT_HOME;
  docConfig["OPT_PHOTOCELL"]= (bool)OPT_PHOTOCELL;
  docConfig["OPT_BOUTONS"]= (bool)OPT_BOUTONS;
  docConfig["OFT"]=config.offsetT;
  docConfig["OFH"]=config.offsetH;
//minuteur
  docConfig["CR"]=CR;
  docConfig["CRSTOP"]=CRStop;
  docConfig["MINUTEUR"]=minuteur;   // secondes restantes
  docConfig["CRTIME"]=config.CrTime;
//boutons
  docConfig["BTN1"]=hardConfig.btn1;
  docConfig["BTN2"]=hardConfig.btn2;
      JsonArray btnclic = docConfig.createNestedArray("btnclic");
    btnclic.add(config.clic[0]);
    btnclic.add(config.clic[1]);
    btnclic.add(config.clic[2]);
    btnclic.add(config.clic[3]);
    btnclic.add(config.clic[4]);
    btnclic.add(config.clic[5]);
  //FX
  docConfig["FXINT"]=config.fxint;
  docConfig["FXCOLOR"]=config.fxcolor;
  docConfig["CRFX"]=config.fxCR;
  docConfig["ALFX"]=config.fxAL;
  docConfig["CRFXSOUND"]=config.fxSoundCR;
  docConfig["ALFXSOUND"]=config.fxSoundAL;
  //MQTT
  docConfig["BROKER"]=config.broker;
  docConfig["SRVBROKER"]=config.servbroker;
  docConfig["UBROKER"]=config.userbroker;
  if (forWeb && config.passbroker[0]) docConfig["PBROKER"]=PASS_MASK;
  else docConfig["PBROKER"]=config.passbroker;
  docConfig["PORTBROKER"]=config.portbroker;
  docConfig["TOPIC"]=topicName+TOPIC_NOTIF;
  docConfig["TOPICSTATE"]=topicName+TOPIC_STATE;
  docConfig["TOPICOPT"]=topicName+TOPIC_OPTIONS;
  docConfig["TOPICCFG"]=topicName+TOPIC_CONFIG;
  docConfig["TEMPOBROKER"]=config.tempobroker;
  docConfig["STATEBROKER"]=statebroker;
  docConfig["PREFIXHA"]=config.prefixdiscovery;
  docConfig["HA"]=config.HA;
  //box
  docConfig["INFO"]=infoBOX;
  docConfig["BOX"]=config.box;
  docConfig["POST"]=config.post;
  docConfig["URL_ACT1"]=config.URL_Action1;
  docConfig["URL_DATA1"]=config.URL_Data1;
  docConfig["URL_ACT2"]=config.URL_Action2;
  docConfig["URL_DATA2"]=config.URL_Data2;
  docConfig["URL_ACT3"]=config.URL_Action3;
  docConfig["URL_DATA3"]=config.URL_Data3;
  docConfig["URL_UPD"]=config.URL_Update;
  docConfig["URL_DATAUPD"]=config.URL_Dataupd;
  JsonArray action = docConfig.createNestedArray("ACTION");
  action.add(config.action[0]);
  action.add(config.action[1]);
  // alarme jours
  JsonArray aday = docConfig.createNestedArray("ALDAY");
    aday.add(config.alDay[0]);
    aday.add(config.alDay[1]);
    aday.add(config.alDay[2]);
    aday.add(config.alDay[3]);
    aday.add(config.alDay[4]);
    aday.add(config.alDay[5]);
    aday.add(config.alDay[6]);
    aday.add(config.alDay[7]);
  //donnee hardConfig
  docConfig["NETCODE"]=netcode;
  docConfig["NETOK"]=netOK;
  docConfig["NTPOK"]=ntpOK;
  docConfig["TYPEMATRICE"]=String(hardConfig.matType);
  docConfig["CABLAGE"]=hardConfig.cablage;
  docConfig["SECURE"]=hardConfig.adminPass[0]!=0;   // mot de passe defini ( jamais sa valeur )
  docConfig["XL"]=hardConfig.XL;
  docConfig["MAXDISPLAY"]=hardConfig.maxDisplay;
  docConfig["MAXZONEMSG"]=hardConfig.maxZonesMsg;
  docConfig["ZONETIME"]=hardConfig.zoneTime;
  docConfig["TOTALZONE"]=_maxZones;
  docConfig["PERSO"]=hardConfig.perso;
  docConfig["SETUP"]=hardConfig.setup;
  JsonArray docZP = docConfig.createNestedArray("ZP");
  for (int i=0;i<MAX;i++) {
  docZP.add(hardConfig.ZP[i]);
  }
  if (flagCreate) docConfig["CONFIG"]=true;
  // envoie config json
  serializeJsonPretty(docConfig,json);
  return json;
}

void saveConfigSys(const char *fileconfig,String json) {
  File  f = LittleFS.open(fileconfig, "w");
  if (!f) {
    Serial.println("Erreur ecriture fichier config");
    return;
   }
   f.print(json);  // sauvegarde de la chaine
   f.close();
}

//// Mesure capteur de temperature ( theme HOME )
void GetTemp() {
  float t,h;
  bool ok = homeRead(t,h);
  Modele = homeModel();
  if (!ok) {
    _dht=false;
    _hum=false;
    temperature = 0;
    humidity= 0;
    heatIndex = 0;
    dewPoint = 0;
    per = 0;
  }
  else {
    _dht=true;
    temperature = t + configSys.offsetT;
    _hum = !isnan(h);
    if (_hum) {
      humidity = h + configSys.offsetH;
      heatIndex = dht.computeHeatIndex(temperature, humidity, false);
      dewPoint = dht.computeDewPoint(temperature,humidity,false);
      per = dht.computePerception(temperature, humidity,true);
    } else {
      // capteur sans humidité ( DS18B20 )
      humidity = 0;
      heatIndex = temperature;
      dewPoint = 0;
      per = 0;
    }
    stamp_DHT=now();
  }

  if (configSys.DEBUG) {
      DBG("Capteur "+Modele+" :"+String(_dht));
       DBG(" T:" + String(temperature) + "°C  H:" + String(humidity) + "%  I:" + String(heatIndex) + " D:" + String(dewPoint) + "  et per :"+ String(per));
  }
}

// fonction audio ( 0:none , 1 : Buzzer , 2 = MP3player , 4 = relais , 5 = sortie PIN digital)
void audio(char action='P')
{
switch (hardConfig.typeAudio) {
  case 1 : // Buzzer - HP
          if (notifAudio.fx>0)
          {
          //  String song= "AdamsFami:d=4,o=6,b=127:8c,f,8a,f,8c,b5,2g,8f,e,8g,e,8e5,a5,2f,8c,f,8a,f,8c,b5,2g,8f,e,8c,d,8e,1f,8c,8d,8e,8f,1p,8d,8e,8f_,8g,1p,8d,8e,8f_,8g,p,8d,8e,8f_,8g,p,c,8e,1f";
                notifAudio.state=true;

                rtttl::begin(AUDIOPINTX, buzMusic[notifAudio.fx]);
            //    rtttl::begin(AUDIOPINTX, song);
                rtttl::play();
             }
          else if (action=='S') {
            rtttl::stop();
            notifAudio.fx=0;
            notifAudio.state=false;
            DBG("fonction stop");
          }
      // fin 1
        break;
      case 2: // MP3 player
      {
       audioSerialBegin(pinAudioRx());
       int vol;
        if (action=='P') {
          vol=floor(notifAudio.volume*30/100);
          DBG("Morceau : "+String(configSys.MP3Notif)+"  volume :"+String(vol));

          //myDFPlayer.begin(mySoftwareSerial);

          myDFPlayer.volume(vol);
          myDFPlayer.playFolder(1,configSys.MP3Notif);
          //myDFPlayer.playMp3Folder(2);
          //myDFPlayer.advertise(configSys.MP3Notif);
        }
        else if (action=='S') {
          myDFPlayer.pause();
        }
      }  // fin 2
      break;
  } // fin switch
  if (action=='P') AUDIONOTIF=true;
  else AUDIONOTIF=false;
}


void cmdLED(bool val,int intLED=configSys.LEDINT,byte C=configSys.color) {
  uint32_t color=couleur[C];
  if (intLED<=0 && hardConfig.typeLED !=2 ) val=false;
  switch (hardConfig.typeLED) {
    case 1 : // Led interne  - true = LOW
    {
      if (val) {
          intLED=constrain(intLED, 0, 100);
        //  configSys.LEDINT=intLED;
          intLED=1024-(round(intLED*1024/100));
      }
      else intLED=1024;
      analogWrite(LEDPIN,intLED);
    } // fin 1
    break;
    case 2 : // relais ou autre sortie ( true= High)
    {

      digitalWrite(LEDPIN,val);
    }
    break;
    case 3 : //Ring
{
  if (val) {
      ring.setBrightness(map(constrain(intLED,0,100),0,100,0,255));
      ring.fill(color);
      ring.show();
    }
    else { ring.clear(); ring.show();}

}
break;
} // fin switch
if (notifLed.fx==0 && !ledFx.active) configSys.LED=val;   // etat veilleuse ( hors effet )
}

// Effets LED **************
// ***************************
// Les effets avancent par petites etapes dans loop() ( ledFxUpdate ) :
// l'affichage , le serveur web et MQTT restent actifs pendant l'effet.

// fin d'effet : retour a l'etat de la veilleuse
void ledFxEnd() {
  ledFx.active=false;
  notifLed.fx=0;
  cmdLED(configSys.LED);
}

// une etape de l'effet en cours ( appelée a chaque tour de loop )
void ledFxUpdate() {
  if (!ledFx.active) return;
  int interval = ledFx.speed;
  if (ledFx.fx==3) interval=40;        // fondu
  else if (ledFx.fx==4) interval=3;    // arc en ciel
  if (millis() - ledFx.last < (uint32_t)interval) return;
  ledFx.last = millis();
  int n = ring.numPixels();

  switch (ledFx.fx) {
    case 2 : // flash
      if (ledFx.step % 2 == 0) cmdLED(true,ledFx.lum,ledFx.color);
      else cmdLED(false,0);
      if (++ledFx.step >= ledFx.loops*2) ledFxEnd();
      break;

    case 3 : { // fondu ( montée puis descente par pas de 5 )
      int half = (ledFx.lum + 4) / 5;
      if (half <= 0) { ledFxEnd(); break; }
      int level = (ledFx.step < half) ? ledFx.step*5 : ledFx.lum - (ledFx.step-half)*5;
      cmdLED(true,level,ledFx.color);
      if (++ledFx.step >= half*2) {
        cmdLED(false,0);
        ledFx.step=0;
        if (++ledFx.loop >= ledFx.loops) ledFxEnd();
      }
      break;
    }

    case 4 : { // arc en ciel avec fondu en entrée et en sortie
      int fadeMax = constrain(ledFx.lum, 1, 100);
      for (int i=0; i<n; i++) {
        uint32_t pixelHue = ledFx.hue + (i * 65536L / n);
        ring.setPixelColor(i, ring.gamma32(ring.ColorHSV(pixelHue, 255, 255 * ledFx.fade / fadeMax)));
      }
      ring.show();
      if (ledFx.hue < 65536) { if (ledFx.fade < fadeMax) ledFx.fade++; }
      else if (ledFx.hue >= (uint32_t)(ledFx.loops-1) * 65536) { if (ledFx.fade > 0) ledFx.fade--; }
      else ledFx.fade = fadeMax;
      ledFx.hue += 256;
      if (ledFx.hue >= (uint32_t)ledFx.loops * 65536) ledFxEnd();
      break;
    }

    case 5 : // balayage : une seule led allumée qui tourne
      ring.clear();
      ring.setPixelColor(ledFx.step, couleur[ledFx.color]);
      ring.show();
      if (++ledFx.step >= n) {
        ledFx.step=0;
        if (++ledFx.loop >= ledFx.loops) ledFxEnd();
      }
      break;

    case 6 : // remplissage led par led
      ring.setPixelColor(ledFx.step, couleur[ledFx.color]);
      ring.show();
      if (++ledFx.step >= n) ledFxEnd();
      break;

    case 7 : // chenillard : allumage puis extinction led par led
      if (ledFx.step < n) ring.setPixelColor(ledFx.step, couleur[ledFx.color]);
      else ring.setPixelColor(ledFx.step - n, 0);
      ring.show();
      if (++ledFx.step >= n*2) {
        ledFx.step=0;
        if (++ledFx.loop >= ledFx.loops) ledFxEnd();
      }
      break;

    default :
      ledFxEnd();
      break;
  }
}

// lance l'effet notifLed.fx ( blocking=true : attend la fin , utilisé au demarrage )
void fxLED(byte c=configSys.fxcolor, bool blocking=false) {
  DBG(" FXLED : valeur fx="+String(notifLed.fx)+" typeLED ="+String(hardConfig.typeLED)+" couleur ="+String(c));
  if (hardConfig.typeLED==1) notifLed.fx = constrain(notifLed.fx, 1, 3);   // led simple : allumé , flash , fondu
  else if (hardConfig.typeLED==2) {notifLed.fx=1;notifLed.speed=100;}    // relais : allumé
  else if (hardConfig.typeLED==3) notifLed.color=c;
  else notifLed.fx=0;
  if (notifLed.fx==0) return;
  if (notifLed.fx==1) {   // allumé jusqu'a la fin de la notification ( geré dans loop )
    cmdLED(true,100);
    return;
  }
  ledFx.active=true;
  ledFx.fx=notifLed.fx;
  ledFx.color=notifLed.color;
  ledFx.lum=notifLed.lum;
  ledFx.speed=notifLed.speed;
  ledFx.loops=max(notifLed.loop,1);
  ledFx.loop=0;
  ledFx.step=0;
  ledFx.hue=0;
  ledFx.fade=0;
  ledFx.last=millis()-1000;   // premiere etape immediate
  if (hardConfig.typeLED==3) { ring.clear(); ring.show(); }
  if (blocking) {
    while (ledFx.active) { ledFxUpdate(); yield(); }
  }
}

void displayNotif(String Msg,uint8_t NZO=zoneMsg,byte type=0,textPosition_t pos=PA_LEFT, uint16_t S=configSys.scrollSpeed ,uint16_t P=configSys.pauseTime , byte fi=1,byte fo=1,char flag='D',byte An=0,int cycle=1,uint8_t lumNotif=configSys.intensity) {
  if (configSys.DEBUG) {
      DBG("**********************");
      DBG("valeur Notification : ");
      DBG("Message : "+Msg);
      DBG("Zone : "+String(NZO)+" Type = "+String(type));
      DBG("Position: "+String(pos)+" Speed = "+String(S)+" Pause : "+String(P));
      DBG("Effet fxIn : "+String(fi)+"  fxOut : "+String(fo)+"  Anim : "+String(An));
      DBG("Flag : "+String(flag));
      DBG("Intensité : "+String(LuN));
       DBG("Intensité parametre : "+String(lumNotif));
      DBG("**********************");
    }


  char tabflag[11]={'D','F','F','A','A','A','X','Y','x','S','T'};
 // Verification Zones
 if (NZO >_maxZones-1 || _maxZones==xl) NZO=zoneMsg;
 // calcul largeur notif
 int maxLed,L,largeurMsg;
 largeurMsg=Msg.length();
 if (NZO==zoneTime) L=xl*5;
 else L=5;
 maxLed=ZWP[NZO]*8;
 if (largeurMsg>floor(maxLed/L) && configSys.ALN && type!=9 && type!=10) type=0;
 // adapte la pause au millieme
 P=P*1000;
 if (P==0) P=1;  // bug sur scroll si egale à zero
 //historique
 if (flag!='I') {
   if (type!=0) flag=tabflag[type];
 }
 if (checkFlag(flag)) addHisto(Msg,NZO,flag);
 //construction notif
 //transfert message
 Msg.toCharArray( Notification[NZO].Notif,BUF_SIZE);
 utf8Ascii(Notification[NZO].Notif);
  Notification[NZO].Alert=true;
  Notification[NZO].type=type;
  Notification[NZO].pos=pos;
  Notification[NZO].speed=S;
  Notification[NZO].pause=P;
  Notification[NZO].fxIn=fi;
  Notification[NZO].fxOut=fo;
 // Notification[NZO].intensity=LuN;
    Notification[NZO].intensity=lumNotif;
  Notification[NZO].cycle=cycle;

  //if (configSys.typeLED>0 && notifLED>0) fxLED(1,notifLED);
  if (hardConfig.typeLED>0 && notifLed.fx>0 ) {nzofx=NZO;fxLED(notifLed.color);}
  if (hardConfig.typeAudio>0 && notifAudio.fx>0 ) {
      notifAudio.nzo=NZO;
      audio();
    }
  //if (music>0 && configSys.typeAudio>0 ) audio('P',music);
  DBG("valeur du switch type :"+String(type));
  switch (type) {
    case 0: // type message scroll
    DBG("mode scroll");
     Notification[NZO].fxIn=1;
     Notification[NZO].fxOut=1;
     break;
    case 1: // type info
    DBG("mode info");
    //Notification[NZO].speed=40;
    if (P<1000) Notification[NZO].pause=1000;
    Notification[NZO].pos=PA_CENTER;
    Notification[NZO].fxIn=24;
    Notification[NZO].fxOut=4;
    break;
    case 2: // type fix
    DBG("mode fix");
    //Notification[NZO].speed=40;
    Notification[NZO].pause=0;
    Notification[NZO].pos=PA_CENTER;
    Notification[NZO].fxIn=0;
    Notification[NZO].fxOut=13;
    break;
    case 3: // animation Pac
    DBG("Animation pac man");
    Notification[NZO].speed=round((24/ZWP[NZO])*5+15);
    //Notification[NZO].pause=0;
    Notification[NZO].pos=PA_LEFT;
    Notification[NZO].fxIn=14;
    Notification[NZO].fxOut=14;
    Notification[NZO].AnIn=0;
    Notification[NZO].AnOut=13;
    break;
    case 4: // animation Pac
    DBG("Animation fleche");
    //P.setSpriteData(heart, W_HEART, F_HEART,heart, W_HEART, F_HEART);
    //Notification[NZO].speed=40;
    //Notification[NZO].pause=0;
    Notification[NZO].pos=PA_LEFT;
    Notification[NZO].fxIn=14;
    Notification[NZO].fxOut=14;
    Notification[NZO].AnIn=1;
    Notification[NZO].AnOut=14;
    break;
    case 5: // animation Pac
    DBG("Animation roll");

    //Notification[NZO].speed=60;
    //Notification[NZO].pause=0;
    Notification[NZO].pos=PA_LEFT;
    Notification[NZO].fxIn=14;
    Notification[NZO].fxOut=14;
    Notification[NZO].AnIn=2;
    Notification[NZO].AnOut=15;
    break;
    case 6: // fx perso
    DBG("fx perso");
    if (Notification[NZO].fxIn==10) Notification[NZO].speed=10;
    if (Notification[NZO].fxIn==11) Notification[NZO].speed=60;
    if (P<1000) Notification[NZO].pause=1000;  // minimum 1s pour voir les effets
    //Notification[NZO].pos=PA_CENTER;
    break;
    case 7: // fx perso
    DBG("animation perso");
    Notification[NZO].pos=PA_LEFT;
    Notification[NZO].fxIn=14;
    Notification[NZO].fxOut=14;
    Notification[NZO].AnIn=An;
    Notification[NZO].AnOut=An;
    break;
    case 9 : // type infoSys
    DBG("mode infoSys");
    Notification[NZO].speed=30;
    Notification[NZO].pause=1000;
    Notification[NZO].pos=PA_CENTER;
    Notification[NZO].fxIn=24;
    Notification[NZO].fxOut=4;
    break;
    case 10 : // affichage DHT
    DBG("mode Print dHT");
    Notification[NZO].speed=20;
    Notification[NZO].pause=3000;
    Notification[NZO].pos=PA_CENTER;
    Notification[NZO].fxIn=24;
    Notification[NZO].fxOut=15;
    break;
  }

}  // fin displaynotif

//lecture historique
void displayHisto() {
//LuN=configSys.intensity;
String msgHisto;
char djh[6];
static int iH=0;
static uint32_t timerhist=0;
if( millis() - timerhist >= 60000) {
              iH = 0;
               timerhist = millis();
              }
time_t t = histNotif[iH].date;
sprintf(djh,"%02d:%02d",hour(t),minute(t));
msgHisto=String(iH+1)+"/"+String(indexHist)+"-(";
msgHisto+=String(djh)+") ";
msgHisto+=histNotif[iH].Notif;
displayNotif(msgHisto);
if (iH>=indexHist-1) iH=0;
else iH++;
}

// chaine decalage
void createHStringXL(char *pH, char *pL)
{

  for (; *pL != '\0'; pL++)  *pH++ = *pL | 0x80; // decalage caractére en positionnant le 8 bit ( 128) à 1
    *pH = '\0'; // termine la chaine
}



void createSecondes(char *Sec)
{

  for (; *Sec != '\0'; Sec++)  *Sec = *Sec + 32;   // decalage caractére de 32
    *Sec = '\0'; // termine la chaine
}

void displayTimer(char *psz,bool f) {
   int h,m,s;
      h  = minuteur / 60 / 60 % 24;
      m = minuteur / 60 % 60;
      s = minuteur % 60;
  char Sec[4] = "";
  sprintf(Sec,"%02d",s);
  createSecondes(Sec);
    if (h>0) sprintf(psz,"%c %1d%c%02d%s",(CRStop ? 91 : 90 ),h,(f || CRStop ? ':' : ' '),m,Sec);
    else if (m>0) sprintf(psz,"%c %02d%s",(CRStop ? 91 : 90 ),m,Sec);
    else sprintf(psz,"%c %02d",(CRStop ? 91 : 90),s);

      // fin minuteur
       if (minuteur==0) {
        CR=false;
        notifAudio.fx=configSys.fxSoundCR;
        //LuN=configSys.intensity;
        displayNotif(configSys.msgMinuteur,zoneTime);
        notifLed=FX_led[configSys.fxCR];
        if (configSys.box) BoutonAction(10 , configSys.action[0] );
       }
}

void displayClock() {
    if (hardConfig.XL) {
      P.setFont(zoneTime,numeric7SegXL);
      P.setFont(zoneXL_H,numeric7SegXL);
      //createHStringXL(msgH, msgL);  // fabrique la chaine Supérieur
      P.displayZoneText( zoneTime , msgL, PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
      P.displayZoneText( zoneXL_H , msgH, PA_CENTER, 0,0, PA_PRINT, PA_NO_EFFECT);
      P.synchZoneStart();
    }
    else {
      P.setFont(zoneTime,clockFont);
      P.displayZoneText( zoneTime, msgL, PA_CENTER, 0,0, PA_PRINT, PA_NO_EFFECT);
    }
}

void getFormatClock(char *psz, bool f = true)
// Code pour affichage time
{

  if (configSys.HOR) {
  if (zoneTime==zoneMsg) displayClock();
  char Sec[4] = "";
  if ((hardConfig.zoneTime<5 && configSys.REV) || (hardConfig.zoneTime<5 && minuteur>0)) configSys.SEC=false;

  if (CR) displayTimer(psz,f);
  else {
    if (configSys.SEC) { sprintf(Sec,"%02d",second());
                        createSecondes(Sec);
                        }
  //sprintf(psz, "%02d%c%02d%s", timeClient.getHours(), (f ? ':' : ' '), timeClient.getMinutes(),Sec);
    sprintf(psz, "%c%02d%c%02d%s%c",(minuteur>0?(CRStop?92:93):' ') ,hour(), (f ? ':' : ' '), minute(),Sec,(configSys.REV?'.':' '));
    }
}
else sprintf(psz,"%c",configSys.charOff);

//sprintf(psz, "%02d%c%02d", timeClient.getHours(), (f ? ':' : ' '), timeClient.getMinutes());
}

void displayDHT() {
  String printDHT;
  //LuN=configSys.intensity;
  GetTemp();
  printDHT=String(temperature,1)+" °C";
    displayNotif(printDHT,zoneTime,10);
}




int sendURL(const char *Url,byte n=0) {
String url = Url;
int httpCode=9;
int testurl= url.length();
if (testurl>=6) {
  http.begin(htclient,url);
  http.setTimeout(2000);   // reponse max 2 s ( evite de figer l'affichage )
    if (configSys.post) {    // requete POST
          String data="{}"; 
          if (n==1) data=configSys.URL_Data1;
          else if (n==2) data=configSys.URL_Data2;
          else if (n==3) data=configSys.URL_Data3;
          else if (n==0) data=configSys.URL_Dataupd;
          else data="{}";
          http.addHeader("Content-Type", "application/json");
           httpCode = http.POST(data);
      }
      else {    // requete GET
          httpCode = http.GET();
      }

    if (configSys.DEBUG) {
          DBG("valeur de URL dans tobox : " + url);
          DBG("valeur httpcode : " + String(httpCode));
        }
  http.end();
  }
        // Specify content-type header
      //http.addHeader("Content-Type", "application/x-www-form-urlencoded");
      // Data to send with HTTP POST
     // String httpRequestData = "api_key=tPmAT5Ab3j7F9&sensor=BME280&value1=24.25&value2=49.54&value3=1005.14";           
      // Send HTTP POST request
     // int httpResponseCode = http.POST(httpRequestData);
      
      // If you need an HTTP request with a content type: application/json, use the following:
      //http.addHeader("Content-Type", "application/json");
      //int httpResponseCode = http.POST("{\"api_key\":\"tPmAT5Ab3j7F9\",\"sensor\":\"BME280\",\"value1\":\"24.25\",\"value2\":\"49.54\",\"value3\":\"1005.14\"}");

      // If you need an HTTP request with a content type: text/plain
      //http.addHeader("Content-Type", "text/plain");
      //int httpResponseCode = http.POST("Hello, World!");
return httpCode;
}

void ToBox(const char *Url,byte numero=0) {
  int httpCode;
  if (configSys.box)  {
    httpCode=sendURL(Url,numero);
    infoBOX=String(numero)+":"+String(httpCode);   // statut en memoire ( renvoyé par /getInfo )
  }
}

int readPhotocell() {
  int sensorValue;
  sensorValue = platformAnalogRead(PINAUTO_LUM); // entree analogique ramenee sur 0-1023
  // inversion valeur sombre=0 et tres lumineur=1023
  //sensorValue = 1023 - sensorValue;
  // apres inversion 1023 signifie led au max ( sombre )
  if (configSys.DEBUG) Serial.println("valeur sensorvalue : "+String(sensorValue));
  return sensorValue;
}

// detection presence photocell
bool isPhotocell() {
  return platformPhotocellPresent(PINAUTO_LUM, configSys.DEBUG);

}

// luminosite auto
// fonction reglage auto luminosite
uint8_t  lumAuto() {
  uint8_t lum;
  int sv;
    if (_photocell) {
    sv=readPhotocell();
    if (configSys.DEBUG) Serial.println("valeur brut "+String(sv));
    // courbe en racine carrée : plus sensible dans les faibles lumieres , ou la photocellule varie peu
    float r=(float)constrain(sv,0,configSys.lumRef)/configSys.lumRef;
    lum=(uint8_t)(configSys.lumMin+(configSys.lumMax-configSys.lumMin)*sqrtf(r)+0.5f);
    }
  else lum=configSys.intensity;
  if (configSys.DEBUG) Serial.println("valeur lum: "+String(lum));
  return lum;
}

void cmdLum(bool val,byte I=configSys.intensity) {
  String msgInfo="";
  configSys.LUM=val;
  if (val) {
    configSys.intensity=lumAuto();
    msgInfo="Auto";
  } else {
    configSys.intensity=I;
    switch (I) {
      case 0 : msgInfo="Min";
      break;
      case 15 : msgInfo="Max";
      break;
      default:msgInfo="L : "+String(I);
      break;
    }
  }
 // LuN=configSys.intensity;
  displayNotif(msgInfo,zoneMsg,9);
}

//websockets
/*
void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  String s((const __FlashStringHelper*) payload);
    switch(type) {
        case WStype_DISCONNECTED:
          //  USE_SERIAL.printf("[%u] Disconnected!\n", num);
            break;
        case WStype_CONNECTED:
            {
                IPAddress ip = webSocket.remoteIP(num);
              //  USE_SERIAL.printf("[%u] Connected from %d.%d.%d.%d url: %s\n", num, ip[0], ip[1], ip[2], ip[3], payload);

				// send message to client
				webSocket.sendTXT(num, "Connected");
            }
            break;
        case WStype_TEXT:

          //  USE_SERIAL.printf("[%u] get Text: %s\n", num, payload);

            // send message to client
            // webSocket.sendTXT(num, "message here");

            // send data to all connected clients
            // webSocket.broadcastTXT("message here");
            break;
        case WStype_BIN:
        //    USE_SERIAL.printf("[%u] get binary length: %u\n", num, length);
        //    hexdump(payload, length);

            // send message to client
            // webSocket.sendBIN(num, payload, length);
            break;
		case WStype_ERROR:
		case WStype_FRAGMENT_TEXT_START:
		case WStype_FRAGMENT_BIN_START:
		case WStype_FRAGMENT:
		case WStype_FRAGMENT_FIN:
			break;
    }

}
*/

//MDNS
void serverMDNS( String Nom_MDNS) {
  // Set up mDNS responder:
 if (!MDNS.begin(Nom_MDNS.c_str())) {
    if (configSys.DEBUG) Serial.println("Error setting up MDNS responder!");
  }

  if (configSys.DEBUG) Serial.println("mDNS responder started : "+Nom_MDNS);

  //mdns.register("fishtank", { description="Top Fishtank", service="http", port=80, location='Living Room' })
  // Add service to MDNS-SD
  MDNS.addService("http", "tcp", 80);
  //MDNS.addService("ws", "tcp", 81);
  MDNS.addService("notifheure", "tcp", 8888); // Announce notifeur service port 8888 TCP
  //MDNS.addServiceTxt("notifheure","tcp", "nom", configSys.hostName);
}

String queryMdns() {
//  MDNSResponder::hMDNSServiceQuery               hMDNSServiceQuery       = 0;
  String ReponseMdns="MDNSreponse:";
  int n = MDNS.queryService("notifheure", "tcp"); // Send out query for esp tcp services

  //if (n==0) ReponseMdns+="0";
for (int i = 0; i < n; ++i) {
    ReponseMdns+= MDNS.IP(i).toString();
    ReponseMdns+=",";
}
int m = MDNS.queryService("notifeur", "tcp"); // Pour les anciennes versions
for (int i = 0; i < m; ++i) {
  ReponseMdns+= MDNS.IP(i).toString();
//  ReponseMdns+="_";
//  ReponseMdns+= MDNS.hostname(i);
 ReponseMdns+=",";
}
if (n==0 && m==0 ) ReponseMdns+="0";
return ReponseMdns;
}

// fonction Options
bool optionsBool( bool *pOpt, String val) {
  bool result=true;
  bool newval;
  if (configSys.DEBUG) Serial.println("Debug valeur bool ="+String(val));
  val.toLowerCase();
  if (val == "true" || val =="1" || val=="on")   newval=true; //*pOpt=true;
  else if (val == "false" || val =="0" || val=="off")  newval=false;  //*pOpt=false;
  else return false;  // valeur invalide : option inchangée
  if (newval != *pOpt) *pOpt=newval;
  else result=false;
  if (configSys.DEBUG)  Serial.println("valeur test = "+String(result));
  return result;
}
// pour objet type byte
void optionsNum(byte *pOpt, String val,int a , int b) {
  int v;
  v = val.toInt();
  *pOpt = constrain(v,a,b);
}
//pour Objet type int
void optionsNum(int *pOpt, String val,int a , int b) {
  int v;
  v = val.toInt();
  *pOpt = constrain(v,a,b);
}
bool validString(String val,int s ,int e) {
  if (val.length()>=s && val.length() <=e) return true;
  else return false;
}

// pour Decoupage chaine
// maxT = nombre d'elements du tableau Opt (les valeurs en trop sont ignorées)
void optionsSplit(byte *Opt,String Val,char split,size_t maxT) {
  if (configSys.DEBUG) Serial.println("valeur de function split :  "+Val);
  int  r=0;
  size_t t=0;

   for (unsigned int i=0; i < Val.length() && t < maxT; i++)
   {
    if(Val.charAt(i) == split)
     {
       Opt[t] = Val.substring(r, i).toInt();
       r=(i+1);
      if (configSys.DEBUG) Serial.println("valeur tableau:  "+String(t)+" - valeur : "+String(Opt[t]));
     t++;
     }
   }
}



void optionsSplit(bool *Opt,String Val,char split,size_t maxT) {
  DBG("valeur de function split bool :  "+Val);
  int  r=0;
  size_t t=0;
   for (unsigned int i=0; i < Val.length() && t < maxT; i++)
   {
    if(Val.charAt(i) == split)
     {
       if (Val.substring(r, i)=="true") Opt[t]=true;
       else Opt[t]=false;
       r=(i+1);
       t++;
     }
   }
}

String setConfig(String key,String value) {
  String rep="Aucune modification";
  bool memupcfg=false;
  if (upCfg==10) memupcfg=true;
  int maxMsg;
  String val;
     if (key=="xl") if (optionsBool(&hardConfig.XL,value)) upCfg=2;
        if (key=="maxdisplay") {optionsNum(&hardConfig.maxDisplay,value,4,80);upCfg=2;}
        if (key=="zonetime") {optionsNum(&hardConfig.zoneTime,value,4,hardConfig.maxDisplay);upCfg=2;}
        if (key=="maxzonemsg") {
          maxMsg=floor(hardConfig.maxDisplay - hardConfig.zoneTime);
          // au plus MAX zones au total ( 1 ou 2 zones horloge + zones message )
          if (maxMsg > MAX-1) maxMsg = MAX-1;
          optionsNum(&hardConfig.maxZonesMsg,value,0,maxMsg);
          upCfg=2;
        }
        if (key=="perso") if (optionsBool(&hardConfig.perso,value)) upCfg=2;
        if (key=="charoff") {configSys.charOff=value.toInt(); upCfg=1;}
        if (key=="setup") if (optionsBool(&hardConfig.setup,value)) upCfg=2;
        if (key=="zp") {optionsSplit(hardConfig.ZP,value,',',ARRAY_LEN(hardConfig.ZP));upCfg=2;}
        if (key=="speed") {optionsNum(&configSys.scrollSpeed,value,5,100);upCfg=1;}
        if (key=="pause") {optionsNum(&configSys.pauseTime,value,0,180);upCfg=1;}
        if (key=="debug") if (optionsBool(&configSys.DEBUG,value)) upCfg=1;
        if (key=="automsg") if (optionsBool(&configSys.ALN,value)) upCfg=1;
        if (key=="box") if (optionsBool(&configSys.box,value)) upCfg=1;

        if (key=="post") if (optionsBool(&configSys.post,value)) upCfg=1;
        if (key=="flag") if(validString(value,0,10)) {
          val=value;
            val.toCharArray(configSys.hflag,sizeof(configSys.hflag));
            upCfg=1;
        }
        if (key=="url1") if(validString(value,0,130)) {
          val=value;
            val.toCharArray(configSys.URL_Action1,sizeof(configSys.URL_Action1));
            upCfg=1;
        }
        if (key=="data1") if(validString(value,2,100)) {
          val=value;
            val.toCharArray(configSys.URL_Data1,sizeof(configSys.URL_Data1));
            upCfg=1;
        }
        if (key=="url2") if(validString(value,0,130)) {
          val=value;
            val.toCharArray(configSys.URL_Action2,sizeof(configSys.URL_Action2));
            upCfg=1;
        }
          if (key=="data2") if(validString(value,2,100)) {
          val=value;
            val.toCharArray(configSys.URL_Data2,sizeof(configSys.URL_Data2));
            upCfg=1;
        }
        if (key=="url3") if(validString(value,0,130)) {
          val=value;
            val.toCharArray(configSys.URL_Action3,sizeof(configSys.URL_Action3));
            upCfg=1;
        }
        if (key=="data3") if(validString(value,2,100)) {
          val=value;
            val.toCharArray(configSys.URL_Data3,sizeof(configSys.URL_Data3));
            upCfg=1;
        }
        if (key=="urlbox") if(validString(value,0,130)) {
          val=value;
            val.toCharArray(configSys.URL_Update,sizeof(configSys.URL_Update));
            upCfg=1;
        }
      if (key=="dataupd") if(validString(value,2,100)) {
          val=value;
            val.toCharArray(configSys.URL_Dataupd,sizeof(configSys.URL_Dataupd));
            upCfg=1;
        }
        if (key=="action") {optionsSplit(configSys.action,value,',',ARRAY_LEN(configSys.action));upCfg=1;}
        if (key=="broker") if (optionsBool(&configSys.broker,value)) {upCfg=10;}
        if (key=="ipbroker") if (validString(value,8,50))
            {  val=value;
              val.toCharArray(configSys.servbroker,sizeof(configSys.servbroker));
              upCfg=1;
            }
        if (key=="ubroker") if (validString(value,1,20))
                  {  val=value;
                    val.toCharArray(configSys.userbroker,sizeof(configSys.userbroker));
                    upCfg=1;

                  }
        // le masque renvoyé tel quel par l'interface web ne remplace pas le mot de passe
        if (key=="pbroker") if (value!=PASS_MASK && validString(value,1,20))
                  {  val=value;
                    val.toCharArray(configSys.passbroker,sizeof(configSys.passbroker));
                    upCfg=1;
                  }
        if (key=="prefixha") if (validString(value,1,20))
          {  val=value;
            val.toCharArray(configSys.prefixdiscovery,sizeof(configSys.prefixdiscovery));
            upCfg=1;
          }
        if (key=="ofh") { configSys.offsetH=value.toFloat();upCfg=1; }
        if (key=="oft") { configSys.offsetT=value.toFloat();upCfg=1; }
        if (key=="ha") if (optionsBool(&configSys.HA,value)) upCfg=1;
        if (key=="portbroker") {optionsNum(&configSys.portbroker,value,1,65535);upCfg=1;}
        if (key=="tempobroker") {optionsNum(&configSys.tempobroker,value,20,600);upCfg=1;}
        if (key=="tempoddht") {optionsNum(&configSys.tempDDHT,value,1,120);upCfg=1;}
        if (key=="btn1") if (optionsBool(&hardConfig.btn1,value)) upCfg=2;
        if (key=="btn2") if (optionsBool(&hardConfig.btn2,value)) upCfg=2;
        if (key=="clic") {optionsSplit(configSys.clic,value,',',ARRAY_LEN(configSys.clic));upCfg=1;}
        if (key=="typeled") {optionsNum(&hardConfig.typeLED,value,0,(OPT_SORTIE ? 3 : 0));upCfg=2;}
        if (key=="fxint") {optionsNum(&configSys.fxint,value,0,100);upCfg=1;}
        if (key=="intled") {optionsNum(&configSys.LEDINT,value,0,100);upCfg=1;}
        if (key=="color") {optionsNum(&configSys.fxcolor,value,0,7);upCfg=1;}
        if (key=="fxcr") {optionsNum(&configSys.fxCR,value,0,5);upCfg=1;}
        if (key=="fxal") {optionsNum(&configSys.fxAL,value,0,5);upCfg=1;}
        if (key=="aucr") {optionsNum(&configSys.fxSoundCR,value,0,30);upCfg=1;}
        if (key=="aual") {optionsNum(&configSys.fxSoundAL,value,0,30);upCfg=1;}
        if (key=="typematrice") {optionsNum(&hardConfig.matType,value,0,3);upCfg=2;}
        if (key=="lummin") {optionsNum(&configSys.lumMin,value,0,15);upCfg=1;}
        if (key=="lummax") {optionsNum(&configSys.lumMax,value,0,15);upCfg=1;}
        if (key=="lumref") {optionsNum(&configSys.lumRef,value,20,1023);upCfg=1;}
        if (key=="cablage") {optionsNum(&hardConfig.cablage,value,0,1);upCfg=2;}
        if (key=="typeaudio") {optionsNum(&hardConfig.typeAudio,value,0,(OPT_AUDIO ? 4 : 0));upCfg=2;}
        if (key=="tzname") { val=value;
          val.toCharArray(hardConfig.TZname,sizeof(hardConfig.TZname));
          upCfg=2;
        }
        if (key=="tzoffset") { optionsNum(&hardConfig.Offset,value,-780,+840);upCfg=2;}
        if (key=="ntpserver") if (validString(value,4,50)) {
                    val=value;
                    val.toCharArray(configSys.NTPSERVER,sizeof(configSys.NTPSERVER));
                    upCfg=1;
            }

    //    if (key=="dstvalue") { optionsNum(&hardConfig.DSTvalue,server.arg(i),0,180);mem=2;}
        if (key=="hostname") if (validString(value,2,15)) {
                          val=value;
                          val.toLowerCase();
                          val.toCharArray(configSys.hostName,sizeof(configSys.hostName));
                          //toLowerCase();
                          upCfg=1;
                        }
        if (key=="name")  if (validString(value,3,20)) {
                            val=value;
                            val.toLowerCase();
                            val.toCharArray(hardConfig.nom,sizeof(hardConfig.nom));
                            //toLowerCase();
                            upCfg=2;
                            }
        if (key=="crtext")   if (validString(value,1,80)) {
                                            val=value;
                                            val.toCharArray(configSys.msgMinuteur,sizeof(configSys.msgMinuteur));
                                            upCfg=1;
                                            }
        if (key=="altext")   if (validString(value,1,80)) {
                                            val=value;
                                            val.toCharArray(configSys.msgAlarme,sizeof(configSys.msgAlarme));
                                            upCfg=1;
                                            }
        if (key=="horon") { optionsSplit(configSys.horon,value+":",':',ARRAY_LEN(configSys.horon));upCfg=1;}
        if (key=="horoff") { optionsSplit(configSys.horoff,value+":",':',ARRAY_LEN(configSys.horoff));upCfg=1;}
        if (key=="hoo") if (optionsBool(&configSys.hoo,value)) upCfg=1;
        if (key=="crtime") {optionsNum(&configSys.CrTime,value,1,120);upCfg=1;}
        if (key=="checktime") {checkntp=true;rep="mise a jour horloge";displayNotif("upTime",zoneTime,2);}
        if (key=="checknet") {testnet();rep=String(netOK);}
        if (key=="mqttconfig") { MQTTconfig();rep="MQTT -> OK";}

        if (key=="wifireset" && value=="true") {rep="Reset WIFI - reboot";upCfg=9;}
        if (key=="allreset" && value=="true") {rep="Reset usine - reboot -";readEConfig(true);upCfg=9;}
        if (key=="reboot" && value=="true") {rep="reboot en cours";upCfg=8;}
        if (key=="setupreset" && value=="true") {readEConfig(true);rep="Reset configuration setup";upCfg=8;}
        if (key=="purge" && value=="true") {LittleFS.remove(fileHist);histoDirty=false;rep=loadHisto(fileHist,histNotif);}

  if (memupcfg)  upCfg=10;
        return rep;
}

// acces protegé ( /Config , /Upload ) : envoie la demande de mot de passe et renvoie false si refusé
bool webAuth() {
  if (hardConfig.adminPass[0]==0) return true;        // pas de mot de passe defini
  if (!server.authenticate(www_username, hardConfig.adminPass)) {
    // interface web ( en-tete X-UI ) : elle affiche sa propre fenetre de connexion ,
    // sinon ( page /Upload , curl , box domotique ) : demande standard du navigateur
    if (server.header("X-UI").length()) server.send(401,"text/plain","Mot de passe requis");
    else server.requestAuthentication(BASIC_AUTH, "NotifheureXL", "Mot de passe requis");
    return false;
  }
  // le navigateur joint le mot de passe tout seul : on refuse les demandes venant d'un autre site
  String origin=server.header("Origin");
  if (origin.length() && origin!="http://"+server.hostHeader() && origin!="https://"+server.hostHeader()) {
    server.send(403,"text/plain","Origine refusee");
    return false;
  }
  return true;
}

// changement du mot de passe ( HTTP uniquement , pas par MQTT ) : 4 a 20 caracteres ASCII sans espace , vide = suppression
bool setAdminPass(const String &value) {
  if (value.length()>0 && (value.length()<4 || value.length()>20)) return false;
  for (unsigned int i=0;i<value.length();i++) if (value[i]<33 || value[i]>126) return false;
  strlcpy(hardConfig.adminPass,value.c_str(),sizeof(hardConfig.adminPass));
  writeEEPROM();
  return true;
}

void handleConfig() {
  if (!webAuth()) return;
  String rep="Aucune modification";
  String info,key,value;
  bool reboot=false,rst=false;
  int arg=0;
  bool http_rx=true;
  if (http_rx) {
    if (configSys.DEBUG) Serial.println("nombre argument : "+String(server.args()));
    // l'argument "plain" ( corps de requete , ajouté par le core ESP8266 ) est ignoré
    // ( ESP32 ne l'ajoute pas pour un formulaire : ne pas sauter le dernier argument )
    arg=server.args();
        for (int i = 0; i < arg; i++) {
              key=server.argName(i);
              if (key=="plain") continue;
              key.toLowerCase();
              value=server.arg(i);
              if (key=="adminpass") {    // traité a part : jamais affiché en debug
                if (setAdminPass(value)) {reboot=true;rep=value.length() ? "OK - Mot de passe enregistre - REBOOT -" : "OK - Mot de passe supprime - REBOOT -";}
                else rep="Erreur , mot de passe : 4 a 20 caracteres sans espace ni accent";
                continue;
              }

              rep=setConfig(key,value);

      if (configSys.DEBUG) {
      info = "Arg n"+ String(i) + "–>";
      info += server.argName(i) + ": ";
      info += server.arg(i) + "\n";
      DBG(info);

                        }// fin debug

  } // fin for
} // fin requete http
if (upCfg>0) rep=commitConfig(reboot,rst);
     server.sendHeader("Access-Control-Allow-Origin", "*");
     server.send(200, "text/plain",rep);
     if (rst || reboot) {
       delay(1000);   // laisse partir la reponse
       if (rst) wifiReset();
       rebootNow(__LINE__);
     }
}

// enregistre les modifications de config ( upCfg ) - commun HTTP et MQTT
// reboot / rst : redemarrage ( et reset wifi ) a faire par l'appelant
String commitConfig(bool &reboot, bool &rst) {
  DBG("valeur switch upCfg: "+String(upCfg));
    int mem=upCfg;
    if (mem==10) { mem=1;reboot=true;}
    bool verif=true;
    String rep="Aucune modification";

  switch (mem) {
    case 1 : {
        rep=createJson(configSys);
        saveConfigSys(fileconfig,rep);
        configDirty=false;   // deja a jour
        rep="OK - Modification config System ";
        if (reboot) rep+=" - REBOOT -";
        break;
      }
    case 2 :{
      //  rep=createJson(configSys);
      //  saveConfigSys(fileconfig,rep);
        if (configSys.DEBUG) debugEeprom(false);
        hardConfig.setup=true;
        applyHardwareOptions();   // options non installées toujours a "absent"
        if (hardConfig.XL && hardConfig.zoneTime*2 > hardConfig.maxDisplay) verif=false;
        if (!hardConfig.XL && hardConfig.zoneTime > hardConfig.maxDisplay) verif=false;
        if (verif) {
        writeEEPROM();
        if (configSys.DEBUG) debugEeprom();
        rep="OK - > Modification System -- Le Notifheure REBOOT -";
        reboot=true;
      } else  {
        reboot=false;
        rep="Erreur , les valeurs ne semblent pas coherentes";
      }
        break;
        }
    case 8 : {
        reboot=true;
        rep="OK - Le Notifheure REBOOT -";
        break;
      }
    case 9 : {
        reboot=true;
        rst=true;
        break;
      }
  }
  upCfg=0;
  return rep;
}

String SetOptions(String key,String value) {
  String rep="No Options";

    if (configSys.DEBUG) Serial.println("option : "+key+" - "+value);
    if (key=="LED") if (optionsBool(&configSys.LED,value)) {upOpt=1;rep="LED:"+String(configSys.LED);cmdLED(configSys.LED);}
    if (key=="COLOR") { optionsNum(&configSys.color,value,0,7);upOpt=1;rep="COLOR :"+String(configSys.color);cmdLED(configSys.LED);}
    if (key=="LEDINT") {
      optionsNum(&configSys.LEDINT,value,0,100);
      cmdLED(configSys.LED,configSys.LEDINT);
      rep="LEDINT : "+String(configSys.LEDINT);
      upOpt=1;
    }
    if (key=="DDHT") if (optionsBool(&configSys.DHT,value)) {upOpt=1;rep="DHT:"+String(configSys.DHT);}
    if (key=="REV") if (optionsBool(&configSys.REV,value)) {upOpt=1;rep="REV:"+String(configSys.REV);}
    if (key=="SEC") if (optionsBool(&configSys.SEC,value)) {upOpt=1;rep="SEC:"+String(configSys.SEC);}
    if (key=="HOR") if (optionsBool(&configSys.HOR,value)) {upOpt=1;rep="HOR:"+String(configSys.HOR);}
    if (key=="LUM") if (optionsBool(&configSys.LUM,value)) {
        upOpt=1;
        cmdLum(configSys.LUM);
        rep="LUM : "+String(configSys.LUM)+" et INT: "+String(configSys.intensity);
      }
      if (key=="TIMEREV") {
        optionsSplit(configSys.timeREV,value+":",':',ARRAY_LEN(configSys.timeREV));
        upOpt=1;
        configSys.REV=true;
        rep="TIMEREV :"+String(configSys.timeREV[0])+"-"+String(configSys.timeREV[1]);
      }
    if (key=="INT") {
      optionsNum(&configSys.intensity,value,0,15);
      cmdLum(false,configSys.intensity);
      upOpt=1;
      rep="INT:"+String(configSys.intensity);
    }
    if (key=="MIN") {
        optionsNum(&minuteur,value,0,35999);
        CR=true;
        rep="MIN:"+String(minuteur/60)+" mn";

        P.displayReset(zoneTime);
        P.displayClear(zoneTime);
      if (hardConfig.XL)  P.displayReset(zoneXL_H);
    }
    if (key=="CR") if (optionsBool(&CR,value)) {rep="CR:"+String(CR);upOpt=2;}
    if (key=="CRSTP") if (optionsBool(&CRStop,value)) {rep="CRSTOP:"+String(CRStop);}
    if (key=="ALD") {optionsSplit(configSys.alDay,value,',',ARRAY_LEN(configSys.alDay));rep="ALD:"+value;upOpt=1;}
    return rep;
}
// demande d'enregistrement de config.json ( differé , regroupe les modifications )
void requestConfigSave() {
  configDirty=true;
  configDirtyAt=millis();
}

void updateOptions() {
  if (upOpt==1) requestConfigSave();
  if ( upOpt==1 || upOpt==2 ) {
      if (configSys.broker) MQTTsend();
      if (configSys.box) sendBox=true;
    }
  upOpt=0;
}

void handleOptions() {
  String key,value,rep;
  for (int i = 0; i < server.args(); i++) {
    key=server.argName(i);
    key.toUpperCase();
    value=server.arg(i);
    rep=SetOptions(key,value);
  }
  if (upOpt>0) updateOptions();
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200,"text/plain",rep);
}

void handleGetInfo() {
  String rep;
  if ( server.hasArg("MDNS")) {
      rep=queryMdns();
    }
else if ( server.hasArg("BOOTLOG")) {
     server.sendHeader("Access-Control-Allow-Origin", "*");
     server.send(200, "text/plain", readBootLog());
     return;
}
else if ( server.hasArg("HISTO")) {

  //   loadHisto(fileHist, histNotif,rep);
     rep=createHisto(histNotif);
}
  else {
  rep=createJson(configSys,false,true);
}
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json",rep);

}

void handleRedirectOpt() {
    server.sendHeader("Location", "/?page=Options", true);
    server.send ( 302, "text/plain", "");
}
void handleRedirectIN() {
    server.sendHeader("Location", "/?page=Infos", true);
    server.send ( 302, "text/plain", "");
}
void handleRedirectSE() {
    server.sendHeader("Location", "/?page=Setup", true);
    server.send ( 302, "text/plain", "");
}
void handleRedirectTI() {
    server.sendHeader("Location", "/?page=Minuteur", true);
    server.send ( 302, "text/plain", "");
}
void handleRedirectAL() {
    server.sendHeader("Location", "/?page=Alarme", true);
    server.send ( 302, "text/plain", "");
}
void initNotif() {
  // initialisation variable Notification
  Nz=zoneMsg;
  Ntype=0;
  Npos=PA_LEFT;
  Sc=configSys.scrollSpeed ;
  Pa=configSys.pauseTime;
  Nflag='N';
  notifLed.fx=0;
  notifLed.lum=configSys.fxint;
  notifLed.loop=1;
  notifLed.color=configSys.color;
  notifLed.speed=50;
  notifAudio.fx=0;
  notifAudio.volume=configSys.volumeAudio;
  notifAudio.piste=configSys.MP3Notif;
  Fi=1;
  Fo=1;
  An=0;
  LuN=configSys.intensity;
  Cyc=1;
}

String prepNotif(String key,String val) {
  String rep="Erreur-NoMsg";
  //displayNotif(String Msg,int NZO=zoneMsg,byte type=0,textPosition_t pos=PA_LEFT, uint16_t S=configSys.scrollSpeed ,uint16_t P=configSys.pauseTime , byte fi=1,byte fo=1)
  key.toUpperCase();
  if (key=="MSG" && val!="") { rep=val;}
  if (key=="NZO" ) { Nz=val.toInt();}
  if (key=="AUDIO") {
    optionsNum(&notifAudio.volume,val,0,100);
    if (notifAudio.volume>0) notifAudio.fx=1;
  }
  if (key=="NUM") {
    if (hardConfig.typeAudio==1) {
            optionsNum(&notifAudio.fx,val,0,30);

          }
    else if (hardConfig.typeAudio==2) optionsNum(&notifAudio.piste,val,0,totalMP3);
  }
  if (key=="LEDFX") {
        optionsNum(&notifLed.fx,val,0,10);
        if (notifLed.fx==2) notifLed.loop=3;
      }
  if (key=="COLOR") { optionsNum(&notifLed.color,val,0,7);}
  if (key=="LOOP") { optionsNum(&notifLed.loop,val,1,10);}
  if (key=="LEDLUM") { optionsNum(&notifLed.lum,val,0,100);}
  if (key=="INTNOTIF" || key=="LUM") { 
    optionsNum(&LuN,val,0,15);
    }
  if (key=="FLASH") notifLed=flash;
  if (key=="BREATH") notifLed=breath;

  if (key=="SPEED" ) { optionsNum(&Sc,val,10,100);}
  if (key=="PAUSE" ) { optionsNum(&Pa,val,0,180);}
  if (key=="FX" ) { optionsNum(&Fo,val,0,28);optionsNum(&Fi,val,0,28);optionsNum(&Ntype,"6",0,9);}
  if (key=="ANIM" ) { optionsNum(&An,val,0,15);optionsNum(&Ntype,"7",0,9);}
  if (key=="CYCLE") { optionsNum(&Cyc,val,0,1000);}
  if (key=="ROLL") Ntype=5;
  if (key=="ARROW") Ntype=4;
  if (key=="PAC") Ntype=3;
  if (key=="FIX") Ntype=2;
  if (key=="INFO") Ntype=1;
  if (key=="TYPE") {
          if (val=="INFO") val=1;
          else if (val=="FIX") val=2;
          else if (val=="PAC") val=3;
          else if (val=="ARROW") val=4;
          else if (val=="ROLL") val=5;
          optionsNum(&Ntype,val,0,9);
        }

if (key=="FI" ) { optionsNum(&Fi,val,0,28);}
if (key=="FO" ) { optionsNum(&Fo,val,0,28);}
if (key=="FIO" ) { optionsNum(&Fo,val,0,28);optionsNum(&Fi,val,0,28);}
if (key=="PLUGIN" ) { Nflag='J';}
if (key=="IMPORTANT" ) { Nflag='I';}
  return rep;
}

void handleNotif() {
  String notif,rep,key,value;
  initNotif();
  rep="";
  notif="";

  //parcours argument http
  for (int i = 0; i < server.args(); i++) {
    key=server.argName(i);
    value=server.arg(i);
    rep=prepNotif(key,value);
    if (rep!="Erreur-NoMsg") notif=rep;
  }

  if (notif!="") {
    displayNotif(notif,Nz,Ntype,Npos,Sc,Pa,Fi,Fo,Nflag,An,Cyc,LuN);
    rep=notif;
    //rep+=": type="+String(Ntype)+" - fi = "+String(Fi)+" - Anim:"+String(An);
  }
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "text/plain","Message : "+rep);
}

// type de matrice choisi dans l'interface ( EEPROM ) , avant chaque P.begin
// broches selon le cablage enregistré ( ESP8266 ) , fixes sur ESP32
uint8_t pinCS() {
#if defined(ESP8266)
  return hardConfig.cablage ? CS_PIN_V0 : CS_PIN_STD;
#else
  return CS_PIN;
#endif
}
uint8_t pinAudioRx() {
#if defined(ESP8266)
  return hardConfig.cablage ? AUDIOPINRX_V0 : AUDIOPINRX_STD;
#else
  return AUDIOPINRX;
#endif
}
// creation de l'afficheur ( une seule fois , avant toute utilisation de P )
void createDisplay() {
  new (parolaMem) MD_Parola(HARDWARE_TYPE, pinCS(), MAX_DEVICES);
}

void applyMatrixType() {
  P.getGraphicObject()->setModuleType((MD_MAX72XX::moduleType_t)hardConfig.matType);
}

void initPrintSystem() {
  applyMatrixType();
  P.begin(1);
  P.setZone(0,0,hardConfig.zoneTime-1);
  P.setFont(ExtASCII);
  P.setIntensity(1);
}

// Fonction serveur
// ************** OTA
void Ota(String hostname) {
  //******* OTA ***************
// Port defaults to 8266
// ArduinoOTA.setPort(8266);

  // Hostname defaults to esp8266-[ChipID]
ArduinoOTA.setHostname((const char *)hostname.c_str());

  // meme mot de passe que l'interface web ( espota.py : option -a )
  if (hardConfig.adminPass[0]) ArduinoOTA.setPassword(hardConfig.adminPass);

  ArduinoOTA.onStart([]() {
        String type;
        if (ArduinoOTA.getCommand() == U_FLASH) type = "sketch";
          else  type = "FS";
          if ((type)=="FS") LittleFS.end();   // NOTE: demontage disque FS pour mise a jour over the Air
        initPrintSystem();
        if (hardConfig.zoneTime <5) {
          P.print("OTA");
          delay(500);
          P.print(type);
        }  else P.print("OTA "+type);
        delay(500);
     //Serial.println("Start updating " + type);
    });
  ArduinoOTA.onEnd([]() {
      P.print("Reboot ...");
     delay(500);
     otaReboot=true;     // redemarrage propre dans loop ( platformRestart )
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {

    if (hardConfig.zoneTime <5) sprintf(Notification[1].Notif,"Up %u%%", (progress / (total / 100)));
    else sprintf(Notification[1].Notif,"Upload  %u%%", (progress / (total / 100)));
    P.print(Notification[1].Notif);
  });
  ArduinoOTA.onError([](ota_error_t error) {
      if (error==OTA_AUTH_ERROR) return;   // mauvais mot de passe : rien n'a commencé , ne pas redemarrer
      P.print("ER ...");
      delay(500);
      rebootNow(__LINE__);
    // OTAerreur=true;
   //if (config.DEBUG) Serial.printf("Error[%u]: ", error);
  });
  ArduinoOTA.setRebootOnSuccess(false);   // redemarrage fait par platformRestart
  ArduinoOTA.begin();
}
//******* FIN OTA ***************
// ****** journal de demarrage ( /config/bootlog.txt , lisible par /getInfo?BOOTLOG=1 )
// raison du redemarrage , resultat de la connexion wifi , portail AP , demande de reboot
#define BOOTLOG "/config/bootlog.txt"
void bootLog(const String &msg) {
  File f=LittleFS.open(BOOTLOG,"a");
  if (!f) return;
  if (f.size()>3000) {           // on garde les 2 derniers fichiers ( ~6 ko )
    f.close();
    LittleFS.remove("/config/bootlog.old");
    LittleFS.rename(BOOTLOG,"/config/bootlog.old");
    f=LittleFS.open(BOOTLOG,"a");
    if (!f) return;
  }
  f.printf("%lus %s\n",millis()/1000,msg.c_str());
  f.close();
}
String readBootLog() {
  String rep;
  const char* files[]={"/config/bootlog.old",BOOTLOG};
  for (const char* n : files) {
    File f=LittleFS.open(n,"r");
    if (f) { rep+=f.readString(); f.close(); }
  }
  return rep;
}
// redemarrage avec trace dans le journal ( ligne du programme a l'origine )
void rebootNow(int line) {
  bootLog("REBOOT demande ligne "+String(line)+" heap="+String(ESP.getFreeHeap()));
  platformRestart();
}

// efface l'ancienne interface web ( V2 , vue.js , environ 320 ko ) si elle est encore presente
void removeOldUI() {
  if (!LittleFS.exists("/classic.html")) return;
  const char* files[]={"/js/about.bcbde33e.js.gz","/js/app.b02d5d90.js.gz","/js/chunk-vendors.8e9dc03f.js.gz",
    "/css/about.317f8705.css.gz","/css/app.11948f8f.css.gz","/css/chunk-vendors.91841345.css.gz","/locales/en.json","/classic.html"};
  for (const char* f : files) LittleFS.remove(f);
  bootLog("ancienne interface web effacee");
}

// reset parametre wifi , relance AP
void wifiReset() {
  WiFiManager wifiManager;
  wifiManager.resetSettings();
  platformEraseWifi();
  delay(1000);
  //ESP.restart();
}
// callback fonction wifimanager
void configModeCallback (WiFiManager *myWifiManager) {
  DBG("Entrez dans mode AP");
  DBG(WiFi.softAPIP());
  bootLog("PORTAIL AP ouvert , wifi status="+String(WiFi.status()));
  P.print("AP mode");
  delay(1000);
  P.print(myWifiManager->getConfigPortalSSID());

  DBG(myWifiManager->getConfigPortalSSID());
}

void wifiMan() {
  //WiFiManager
  //Local intialization. Once its business is done, there is no need to keep it around
WiFiManager wifiManager;
  //reset saved settings
  //wifiManager.resetSettings();
  //set adresse ip static
  //wifiManager.setAPStaticIPConfig(IPAddress(10,0,1,1), IPAddress(10,0,1,1), IPAddress(255,255,255,0));
  //timeout de 3 mn sur AP
  wifiManager.setConfigPortalTimeout(150);
  // connexion : 20 s par essai ( 3 s par defaut , trop court pour certaines box ) , 3 essais
  wifiManager.setConnectTimeout(20);
  wifiManager.setConnectRetries(3);
#if defined(ESP32)
  wifiManager.setCleanConnect(true);       // deconnexion propre avant chaque essai ( ESP32 uniquement )
#endif
  wifiManager.setWiFiAutoReconnect(true);  // reconnexion auto si le wifi tombe
  // apres enregistrement dans le portail : on quitte le portail meme si la connexion echoue ,
  // puis redemarrage pour repartir proprement avec les nouveaux identifiants
  wifiManager.setBreakAfterConfig(true);
  static bool wifiSaved = false;
  wifiManager.setSaveConfigCallback([]() { wifiSaved = true; });
  WiFiManagerParameter custom_text("<p>Portail AP Notifheure XL</p>");
  wifiManager.addParameter(&custom_text);
  wifiManager.setAPCallback(configModeCallback);
  //fetches ssid and pass from eeprom and tries to connect
  //if it does not connect it starts an access point with the specified name
  //here  "AutoConnectAP"
  //and goes into a blocking loop awaiting configuration
  //wifiManager.autoConnect("AutoConnectAP");
  //or use this for auto generated name ESP + ChipID
unsigned long wifiT0=millis();
platformWifiTrackReasons();   // codes de refus de la box , pour le journal
// wifi deja enregistré : on insiste ( 6 essais de 20 s ) sans ouvrir le portail ,
// certaines box refusent l'appareil quelques minutes apres un redemarrage
bool hasSaved = wifiManager.getWiFiIsSaved();
if (hasSaved) {
  wifiManager.setEnableConfigPortal(false);
  wifiManager.setConnectRetries(6);
  P.print("WiFi ...");
}
bool connected = wifiManager.autoConnect("AP-NotifXL");
if (!connected && hasSaved) {
  // toujours pas de connexion : portail en dernier recours
  bootLog("WIFI echec apres "+String((millis()-wifiT0)/1000)+"s status="+String(WiFi.status())+" refus box: "+platformWifiReasons());
  wifiManager.setEnableConfigPortal(true);
  wifiManager.setConnectRetries(3);
  connected = wifiManager.startConfigPortal("AP-NotifXL");
}
bootLog(String("WIFI ")+(connected?"connecte":"ECHEC")+" en "+String((millis()-wifiT0)/1000)+"s status="+String(WiFi.status())+" rssi="+String(WiFi.RSSI())+" refus box: "+platformWifiReasons()+(wifiSaved?" ( identifiants saisis au portail )":""));
if (wifiSaved) {
      // nouveaux identifiants enregistrés depuis le portail
      P.print(connected ? "Wifi OK" : "Reboot");
      delay(1500);
      rebootNow(__LINE__);
  }
if (!connected) {
          // pas de connexion et portail expiré : nouvel essai apres redemarrage
          P.print("erreur AP");
            delay(200);
            rebootNow(__LINE__);
            delay(200);
      }

}

//*****************************************
// Gestion de l'heure
//*****************************************
// Recherche la regle POSIX d'un fuseau IANA ( ex "Europe/Paris" -> "CET-1CEST,M3.5.0,M10.5.0/3" )
bool tzLookup(const char* name, char* rule, size_t len) {
  char key[40];
  size_t i=0;
  // meme encodage que TZ.h : '/' -> '_' , '-' -> 'm' , '+' -> 'p'
  for (; name[i] && i<sizeof(key)-1; i++) {
    char c=name[i];
    if (c=='/') c='_';
    else if (c=='-') c='m';
    else if (c=='+') c='p';
    key[i]=c;
  }
  key[i]='\0';
  const char* p=TZ_DB;
  while (pgm_read_byte(p)) {
    const char* r = p + strlen_P(p) + 1;   // regle associée au nom
    if (strcmp_P(key,p)==0) {
      strncpy_P(rule,r,len-1);
      rule[len-1]='\0';
      return true;
    }
    p = r + strlen_P(r) + 1;               // entrée suivante
  }
  return false;
}

// Regle POSIX a utiliser : fuseau IANA si connu , sinon decalage fixe ( sans heure d'ete )
void tzRule(char* rule, size_t len) {
  if (!tzLookup(hardConfig.TZname,rule,len)) {
    int off=hardConfig.Offset;   // minutes , positif a l'est de Greenwich
    // en POSIX le signe est inversé : UTC+1 s'ecrit "UTC-1:00"
    snprintf(rule,len,"UTC%c%d:%02d",(off>=0 ? '-' : '+'),abs(off)/60,abs(off)%60);
  }
}

// Heure locale au format "epoch local" ( utilisé par TimeLib : hour() , minute() , now() ... )
// retourne 0 tant que l'heure n'a pas été synchronisée
time_t localEpoch() {
  time_t utc=time(nullptr);
  if (utc < (time_t)_refTime) return 0;
  struct tm lt;
  localtime_r(&utc,&lt);
  tmElements_t te;
  te.Second=lt.tm_sec;
  te.Minute=lt.tm_min;
  te.Hour=lt.tm_hour;
  te.Day=lt.tm_mday;
  te.Month=lt.tm_mon+1;
  te.Year=lt.tm_year+1900-1970;
  time_t loc=makeTime(te);
  currentOffset=(loc-utc)/60;
  return loc;
}

// callback SDK : appelé a chaque synchro SNTP reussie ( pas de traitement long ici )
void onTimeSync() {
  ntpSyncEvent=true;
}

// demarre ( ou relance ) la synchro SNTP avec le fuseau configuré
void startNTP() {
  char rule[64];
  tzRule(rule,sizeof(rule));
  platformConfigTime(rule,configSys.NTPSERVER);
  setSyncProvider(localEpoch);   // TimeLib relit l'horloge systeme ...
  setSyncInterval(60);           // ... toutes les 60 s ( plus de derive )
  if (configSys.DEBUG) Serial.println("NTP : "+String(configSys.NTPSERVER)+" - fuseau "+String(hardConfig.TZname)+" -> "+String(rule));
}

// prise en compte d'une synchro NTP ( a appeler depuis loop )
void handleTimeSync() {
  if (!ntpSyncEvent) return;
  ntpSyncEvent=false;
  time_t t=localEpoch();
  if (t==0) return;
  setTime(t);
  if ( _startTime < (long)_refTime ) _startTime=now();
  _lastSynchro=now();
  ntpOK=true;
  DBG("Synchro NTP ok - decalage UTC : "+String(currentOffset)+" mn");
  if (manualSync) {
    manualSync=false;
    displayNotif("Ok",zoneTime,9);
  }
}

// synchro manuelle ( demandée depuis l'interface ) - resultat affiché par handleTimeSync ou loop
void checkTime() {
  ntpSyncEvent=false;
  manualSync=true;
  manualSyncStart=millis();
  startNTP();   // relance une requete SNTP immediate
}



void Led_out() {
  if (configSys.DEBUG) Serial.println("setup led : "+String(hardConfig.typeLED));

  switch (hardConfig.typeLED) {
    case 1 : // Led interne
    {
    platformPwmInit();   // plage PWM 0-1024 ( utilisée par cmdLED )
    pinMode(LEDPIN,OUTPUT);
    digitalWrite(LEDPIN,!configSys.LED);
    }
    break;
    case 2 : // autres , relais
    {
    pinMode(LEDPIN,OUTPUT);
    digitalWrite(LEDPIN,configSys.LED);
    }
    break;
    case 3 : // ring neopixel
    {
      int Br;
      Br=map(configSys.fxint,0,100,0,255);
      ring.begin();           // INITIALIZE NeoPixel ring object (REQUIRED)
      ring.setBrightness(Br); // Set BRIGHTNESS to about 1/5 (max = 255)
      ring.show();            // Turn OFF all pixels ASAP
    }
    break;
  } // fin switch
}

void BoutonAction(byte btn , byte btnclic ) {
int actionClick=0;
int m=0;
static byte clicstate=1;
if (btn==10) actionClick=btnclic;
else if (btnclic < 4 ) {
      if (btn==1) actionClick=configSys.clic[btnclic-1];
      else if (btn==2) actionClick=configSys.clic[btnclic+2];
      else actionClick=0;
    }
else if (btnclic>100)  actionClick=btnclic;
else actionClick=0;

switch (actionClick) {

    case 1: //  Affiche ou non les secondes
          configSys.SEC=!configSys.SEC;
          m=1;
      break;
      case 2: //ON / OFF horloge
         configSys.HOR=!configSys.HOR;
          m=1;
      break;
      case 3:
      if (clicstate==1) {
        cmdLum(false,0);
        }
        if (clicstate==2) {
          cmdLum(false,15);
        }
        if (clicstate==3) {
        cmdLum(true);
        }
          if (++clicstate > 3) clicstate=1;   // min -> max -> auto -> min ...
          m=1;
      break;
      case 4 :cmdLED(!configSys.LED);
      m=1;
  break;
      case 5 :  //affichage Historique
      if (indexHist>0) displayHisto();
      else {
        //LuN=configSys.intensity;
        displayNotif("Aucun historique");
      }
      break;
      case 6 : // affichage / masque Minuteur
              CR=!CR;
              break;
      case 7 : //Lancer Minuteur
              minuteur = configSys.CrTime*60;
              CR=true;
      break;
      case 8 : //URL Action 1
                ToBox(configSys.URL_Action1,1);
      break;
      case 9 : //URL Action 1
                ToBox(configSys.URL_Action2,2);
      break;
      case 10 : //URL Action 1
                ToBox(configSys.URL_Action3,3);
      break;
    default:

      break;
  }
  if (m==1) {
      if (configSys.broker) MQTTsend();
      sendBox=true;
}
//
if (configSys.broker) {
    char topicN[80];
    char payload[10];
    String t="";
    String pl="";
    t=topicName+"/btn"+String(btn);
    pl=String(btnclic);
    t.toCharArray(topicN,80);
    pl.toCharArray(payload,10);
    MQTTclient.publish(topicN, payload);
 }
}

void testnet() {
  netcode=sendURL("http://byfeel.info/testxl/");
  if (netcode == 301 ) netOK=true;
  else netOK=false;
}

void infoSetup(int step,String txt="") {
P.print(txt);
notifLed.fx=step;
notifLed.lum=BRIGHTNESS;
if (hardConfig.typeLED==1)  {
  notifLed.loop=3;
}
else if (hardConfig.typeLED==3)  {
notifLed.fx=notifLed.fx+2;
}
else notifLed.fx=0;
if (notifLed.fx>0) fxLED(Blue,true);
}

void alarme() {
  // detection jour weelday()
  bool okDay=false;
  for (int i=1;i<8;i++) {
    if (configSys.alDay[i]==true && weekday()==i )  okDay=true;
  }
  // Si jour ok
  if (okDay==true) {
        DBG("Mode alarme");
        //LuN=configSys.intensity;
        notifLed=FX_led[configSys.fxAL];
        notifAudio.fx=configSys.fxSoundAL;
        displayNotif(configSys.msgAlarme,zoneTime);
        if (configSys.box) BoutonAction(10 , configSys.action[1] );
      }
}
// uptime string
String uptostring(long up ) {
      int seconds = (up);
      int days = seconds / (24 * 3600);
      seconds = seconds % (24 * 3600); 
      int hours = seconds / 3600;
      seconds = seconds % 3600;
      int minutes = seconds /  60;
      seconds = seconds % 60;
      return { (String(days) +"d " + String(hours) +"h " + String(minutes) +"m "+ String(seconds) +"s").c_str() };
}

//mqtt
void MQTTsend() {
  //update info temp
      GetTemp();
  String t;
//  char topicS[80];
  char buffer[512];
  DynamicJsonDocument docMqtt(768);
 
  if (_dht) {
  docMqtt["temperature"] = (String)temperature;
  if (_hum) docMqtt["humidity"]= (String)humidity;
  }
  docMqtt["rssi"] = String(WiFi.RSSI());
  docMqtt["up"] = uptostring(now()-_startTime);
  docMqtt["ip"] = String(WiFi.localIP().toString());
  docMqtt["sec"] = configSys.SEC;
  docMqtt["hor"] = configSys.HOR;
  docMqtt["lum"] = configSys.LUM;
  //docMqtt["rev"] = configSys.REV;
  //docMqtt["cr"] = CR;
  // Si led
  if (hardConfig.typeLED >0 ) {
    docMqtt["led"] =configSys.LED;
    if (configSys.LED)  docMqtt["ledState"] ="on";
      else docMqtt["ledState"] ="off";
    if (hardConfig.typeLED == 1 || hardConfig.typeLED == 3) {
    docMqtt["ledint"] =(String)configSys.LEDINT;
    // home assistant brillance sur 8 bits
    int brightnessLed=configSys.LEDINT;
   brightnessLed = map(brightnessLed,0,100,0,255);
    docMqtt["brightnessLed"] =(String)brightnessLed;
    }
  }
  DBG("envoie publication MQTT");
  //docMqtt["temperature"]=String(temperature);
  size_t n = serializeJson(docMqtt, buffer);
  t=topicName+String(TOPIC_STATE);
  DBG(t);
  //t.toCharArray(topicS,80);
  MQTTclient.publish(t.c_str(), buffer,n);
}


void MQTTcallback(char* topic, byte* payload, unsigned int length) {
String t;
t=topic;
DynamicJsonDocument docMqtt(1024);   // message entrant ( textes non copiés )
deserializeJson(docMqtt, payload, length);
String KeyValue,key,val;
if (configSys.DEBUG)   Serial.println("Message MQTT ["+t+"] ");
// notification
if (t.indexOf(TOPIC_NOTIF)>10) {
  int  r=0;
  int index=0;
  char split=';';
  if (docMqtt.containsKey("msg")) {
    String msg,opt;
    msg=docMqtt["msg"]|"";
    opt=docMqtt["opt"]|"";
    if (msg!="") {
          initNotif();
          if (opt!="") opt+=split;
          DBG("msg:"+msg+" opt:"+opt);
          for (int i=0; i < opt.length(); i++)
              {
                if(opt.charAt(i) == split)
                  {
                    KeyValue= opt.substring(r, i);
                    KeyValue+="=";
                    index=KeyValue.indexOf("=");
                    if (index>=0) {
                      key=KeyValue.substring(0,index);
                      val=KeyValue.substring(index+1,KeyValue.length()-1);
                      DBG("key = "+key+" val = "+val);
                      prepNotif(key,val);
                      }
                  r=(i+1);
                  }
                }  // fin for
                Nflag='Q';
                displayNotif(msg,Nz,Ntype,Npos,Sc,Pa,Fi,Fo,Nflag,An,Cyc,LuN);
          }  // fin test message non vide
  } // fin clé message
} // fin topic messages
else if (t.indexOf(TOPIC_OPTIONS)>10) {
 JsonObject root = docMqtt.as<JsonObject>();
  for (JsonPair kv : root) {
      key=kv.key().c_str();
      key.toUpperCase();
      val=kv.value().as<String>();
      if (key=="LEDINT" ) {
            int valnumber;
            valnumber = atoi(val.c_str());
            valnumber = map(valnumber,0,255,0,100);
            val=String(valnumber);
      }
      SetOptions(key,val);
            if (configSys.DEBUG) Serial.println("options : clé="+key+" - val="+String(val));
  }
      if (upOpt>0) updateOptions();
     
}
else if (t.indexOf(TOPIC_CONFIG)>10) {

  JsonObject root = docMqtt.as<JsonObject>();
  for (JsonPair kv : root) {
      key=kv.key().c_str();
      key.toLowerCase();
      val=kv.value().as<String>();
      setConfig(key,val);
      if (configSys.DEBUG) Serial.println("Config: clé="+key+" - val="+String(val));
  }
      if (upCfg>0) {
        bool reboot=false,rst=false;
        DBG(commitConfig(reboot,rst));
        if (rst || reboot) {
          delay(500);
          if (rst) wifiReset();
          rebootNow(__LINE__);
        }
      }
           
}
/*
  payload[length] = '\0';
  String s = String((char*)payload);
  DBG("test s : "+s);
  /*for (int i = 0; i < length; i++) {
    DBGN((char)payload[i]);
  }*/
}

void MQTTsouscription(String t) {
  char topicN[80];
  t.toCharArray(topicN,80);
  DBGN("topic souscription : ");
  DBG(topicN);
  if (MQTTclient.subscribe(topicN,0)) {
      if (configSys.DEBUG) Serial.println("souscription ok");
  } else   if (configSys.DEBUG) Serial.println("Erreur souscription");
}

void MQTTdevice(JsonDocument &doc) {
    JsonObject device = doc.createNestedObject("dev");
    device["ids"]=idNotif;
    device["mf"]="byfeel";
    device["mdl"]=String(_HARDWARE)+" - Chip: "+espType+" "+" "+chipID+" ( "+mdnsName+".local )";
    device["name"]="NotifHeure_"+String(hardConfig.nom);
    device["sw"]=_VERSION;
    device["cu"]="http://"+String(WiFi.localIP().toString());

    //JsonArray cns = device.createNestedArray("cns");
    //JsonArray cns_ip = cns.createNestedArray();
    //cns_ip.add("mac");
    //cns_ip.add("01:02:03:04:05:06");

}


void MQTTconfig() {
  int buf=100;
  char topicN[buf];
  String t="";
  String tt="";
  String nomHA="";
  //preparation json to send
  tt=String(configSys.prefixdiscovery)+"/sensor/"+idNotif;
  nomHA="notif_"+String(hardConfig.nom);
      char buffer[1000];
      DynamicJsonDocument docMqtt(capacityMQTT);
      if (_dht) {
         MQTTdevice(docMqtt);
      // creation sensor
      // Creation capteur temperature  topicName+String(TOPIC_STATE)
      docMqtt["~"]=topicName;
      docMqtt["avty_t"]="~"+String(TOPIC_AVAIL);   // en ligne / hors ligne
      docMqtt["stat_t"] ="~"+String(TOPIC_STATE);
      // temperature
      docMqtt["name"] =nomHA+"_T";
      docMqtt["device_class"] ="temperature";
      docMqtt["val_tpl"] ="{{ value_json.temperature}}";
      docMqtt["unit_of_meas"] ="°C";
      docMqtt["uniq_id"] ="temp_"+idNotif;
      serializeJson(docMqtt, buffer);
      t=tt+"/temperature/config";
      t.toCharArray(topicN,buf);
      MQTTclient.publish(topicN, buffer,true);
//    Humidity
      if (_hum) {
      docMqtt["name"] =nomHA+"_H";
      docMqtt["device_class"] ="humidity";
      docMqtt["val_tpl"] ="{{ value_json.humidity}}";
      docMqtt["unit_of_meas"] ="%";
      docMqtt["uniq_id"] ="hum_"+idNotif;
      serializeJson(docMqtt, buffer);
      t=tt+"/humidity/config";
      t.toCharArray(topicN,buf);
      MQTTclient.publish(topicN, buffer,true);
      }
      }
    // sensor text
     docMqtt.clear();
      tt=String(configSys.prefixdiscovery)+"/sensor/"+idNotif;
      MQTTdevice(docMqtt);
      docMqtt["~"]=topicName;
      docMqtt["avty_t"]="~"+String(TOPIC_AVAIL);   // en ligne / hors ligne
      docMqtt["stat_t"] ="~"+String(TOPIC_STATE);
      // signal wifi
      docMqtt["name"] =nomHA+"_wifi";
      docMqtt["device_class"] ="signal_strength";
      docMqtt["val_tpl"] ="{{ value_json.rssi}}";
      docMqtt["unit_of_meas"] ="dBm";
      docMqtt["uniq_id"] ="rssi_"+idNotif;;
       size_t n = serializeJson(docMqtt, buffer);
      serializeJson(docMqtt, buffer);
      t=tt+"/wifi/config";
      t.toCharArray(topicN,buf);
      MQTTclient.publish(topicN, buffer,n);
          // uptime
      docMqtt.clear();
      tt=String(configSys.prefixdiscovery)+"/sensor/"+idNotif;
      MQTTdevice(docMqtt);
      docMqtt["~"]=topicName;
      docMqtt["avty_t"]="~"+String(TOPIC_AVAIL);   // en ligne / hors ligne
      docMqtt["icon"] ="mdi:clock-start";
      docMqtt["stat_t"] ="~"+String(TOPIC_STATE);
      docMqtt["name"] =nomHA+"_uptime";
      docMqtt["val_tpl"] ="{{ value_json.up}}";
 
      docMqtt["uniq_id"] ="up_"+idNotif;;
      n = serializeJson(docMqtt, buffer);
      serializeJson(docMqtt, buffer);
      t=tt+"/up/config";
      t.toCharArray(topicN,buf);
      MQTTclient.publish(topicN, buffer,n);
      // uptime
      docMqtt.clear();
      tt=String(configSys.prefixdiscovery)+"/sensor/"+idNotif;
      MQTTdevice(docMqtt);
      docMqtt["~"]=topicName;
      docMqtt["avty_t"]="~"+String(TOPIC_AVAIL);   // en ligne / hors ligne
      docMqtt["icon"] ="mdi:ip-network";
      docMqtt["stat_t"] ="~"+String(TOPIC_STATE);
      docMqtt["name"] =nomHA+"_ip";
      docMqtt["val_tpl"] ="{{ value_json.ip}}";
 
      docMqtt["uniq_id"] ="ip_"+idNotif;;
      n = serializeJson(docMqtt, buffer);
      serializeJson(docMqtt, buffer);
      t=tt+"/ip/config";
      t.toCharArray(topicN,buf);
      MQTTclient.publish(topicN, buffer,n);
    //binary sensor
    


  //  Switch
    docMqtt.clear();
      tt=String(configSys.prefixdiscovery)+"/switch/"+idNotif;
       MQTTdevice(docMqtt);
  //switch mqtt secondes
    docMqtt["~"]=topicName;
      docMqtt["avty_t"]="~"+String(TOPIC_AVAIL);   // en ligne / hors ligne
    docMqtt["stat_t"] ="~"+String(TOPIC_STATE);
    docMqtt["name"]=nomHA+"_sec";
    docMqtt["cmd_t"]="~"+String(TOPIC_OPTIONS);
    docMqtt["val_tpl"] ="{{ value_json.sec }}";
    docMqtt["stat_on"] =true;
    docMqtt["stat_off"] =false;
    docMqtt["pl_on"] ="{'sec':'true'}";
    docMqtt["pl_off"] ="{'sec':'false'}";
    docMqtt["uniq_id"] ="sec_"+idNotif;
     n = serializeJson(docMqtt, buffer);
    t=tt+"/sec/config";
    t.toCharArray(topicN,buf);
    MQTTclient.publish(topicN, buffer,n);

    //switch mqtt horloge
    docMqtt["name"]=nomHA+"_hor";
    docMqtt["val_tpl"] ="{{ value_json.hor }}";
    docMqtt["pl_on"] ="{'hor':'true'}";
    docMqtt["pl_off"] ="{'hor':'false'}";
    docMqtt["uniq_id"] ="hor_"+idNotif;
    n = serializeJson(docMqtt, buffer);
    t=tt+"/hor/config";
    t.toCharArray(topicN,buf);
    MQTTclient.publish(topicN, buffer,n);

if ( _photocell) {
        //switch mqtt auto
    docMqtt["name"]=nomHA+"_lum";
    docMqtt["val_tpl"] ="{{ value_json.lum }}";
    docMqtt["pl_on"] ="{'lum':'true'}";
    docMqtt["pl_off"] ="{'lum':'false'}";
    docMqtt["uniq_id"] ="lum_"+idNotif;
    n = serializeJson(docMqtt, buffer);
    t=tt+"/lum/config";
    t.toCharArray(topicN,buf);
    MQTTclient.publish(topicN, buffer,true);
  }
if (hardConfig.typeLED >0 ) {
  docMqtt.clear();
   tt=String(configSys.prefixdiscovery)+"/light/"+idNotif;
    MQTTdevice(docMqtt);
  docMqtt["~"]=topicName;
      docMqtt["avty_t"]="~"+String(TOPIC_AVAIL);   // en ligne / hors ligne
  docMqtt["stat_t"] ="~"+String(TOPIC_STATE);
  docMqtt["name"]=nomHA+"_led";
  docMqtt["schema"] = "template";
  docMqtt["cmd_t"]="~"+String(TOPIC_OPTIONS);
  docMqtt["stat_tpl"] ="{{ value_json.ledState }}";
  docMqtt["cmd_off_tpl"] ="{'led':'false'}";
  if (hardConfig.typeLED == 1 || hardConfig.typeLED == 3 ) {
  docMqtt["cmd_on_tpl"] ="{'led':'true'  {%- if brightness is defined -%},'ledint':'{{ brightness }}' {%- endif -%} }";
  docMqtt["bri_tpl"] ="{{ value_json.brightnessLed }}";
  }
  else docMqtt["cmd_on_tpl"] ="{'led':'true'}";
  docMqtt["uniq_id"] ="led_"+idNotif;
    n = serializeJson(docMqtt, buffer);
    t=tt+"/led/config";
    t.toCharArray(topicN,buf);
    MQTTclient.publish(topicN, buffer,n);
  }
  if (hardConfig.btn1 ) {
    // Si bouton 1
    // '{"automation_type":"trigger","device":{"identifiers":["0AFFD234"],"name":"Bouton 1"}, "topic": "MQTT_button/button1", "payload":"PRESS", "type": "button_short_press", "subtype": "button_1"}'
    docMqtt.clear();
     MQTTdevice(docMqtt);
    tt=String(configSys.prefixdiscovery)+"/device_automation/"+idNotif+"/boutons";
    tt=String(configSys.prefixdiscovery)+"/device_automation/"+idNotif;
    docMqtt["atype"]="trigger";
    docMqtt["t"]=String(topicName+"/btn1");
    docMqtt["stype"]="button_1";
    // simple clic
    docMqtt["type"]="button_short_press";
    docMqtt["pl"]="1";
    n = serializeJson(docMqtt, buffer);
    t=tt+"/btn1-1"+"/config";
    t.toCharArray(topicN,buf);
    MQTTclient.publish(topicN, buffer,n);
        // Double clic
    docMqtt["type"]="button_double_press";
    docMqtt["pl"]="2";
    n = serializeJson(docMqtt, buffer);
    t=tt+"/btn1-2"+"/config";
    t.toCharArray(topicN,buf);
    MQTTclient.publish(topicN, buffer,n);
        // triple clic
    docMqtt["type"]="button_triple_press";
    docMqtt["pl"]="3";
    n = serializeJson(docMqtt, buffer);
    t=tt+"/btn1-3"+"/config";
    t.toCharArray(topicN,buf);
    MQTTclient.publish(topicN, buffer,n);
  }
  if ( hardConfig.btn2 ) {
    // si bouton 2
        docMqtt.clear();
     MQTTdevice(docMqtt);
    tt=String(configSys.prefixdiscovery)+"/device_automation/"+idNotif;
    docMqtt["atype"]="trigger";
    docMqtt["t"]=String(topicName+"/btn2");
    docMqtt["stype"]="button_2";
    // simple clic
    docMqtt["type"]="button_short_press";
    docMqtt["pl"]="1";
    n = serializeJson(docMqtt, buffer);
    t=tt+"/btn2-1"+"/config";
    t.toCharArray(topicN,buf);
    MQTTclient.publish(topicN, buffer,n);
        // Double clic
    docMqtt["type"]="button_double_press";
    docMqtt["pl"]="2";
    n = serializeJson(docMqtt, buffer);
    t=tt+"/btn2-2"+"/config";
    t.toCharArray(topicN,buf);
    MQTTclient.publish(topicN, buffer,n);
        // Triple clic
    docMqtt["type"]="button_triple_press";
    docMqtt["pl"]="3";
    n = serializeJson(docMqtt, buffer);
    t=tt+"/btn2-3"+"/config";
    t.toCharArray(topicN,buf);
    MQTTclient.publish(topicN, buffer,n);
  }
  startSend=false;
}

boolean MQTTconnect() {
  String t="";
  //    Serial.print("Attente  MQTT connection...");
      String clientId = "NotifheureClient-";
      //clientId += String(random(0xffff), HEX);
      clientId += idNotif;
    // Attempt to connect
  // dernier message ( LWT ) : le broker publie "offline" si le Notifheure disparait
  availTopic=topicName+String(TOPIC_AVAIL);
  if (MQTTclient.connect(clientId.c_str(),configSys.userbroker,configSys.passbroker,availTopic.c_str(),0,true,"offline")) {
      // connexion ok
        statebroker=true;
        MQTTclient.publish(availTopic.c_str(),"online",true);

      //****************************************
      // Souscription pour reception des message
      //*****************************************
      // souscription notification
        t=topicName+String(TOPIC_NOTIF);
        MQTTsouscription(t);
      // souscription options
        t=topicName+String(TOPIC_OPTIONS);
        MQTTsouscription(t);
      // souscription config
        t=topicName+String(TOPIC_CONFIG);
        MQTTsouscription(t);
    // envoie de la config auto à la premiere connection
    if (startSend && configSys.HA) MQTTconfig();

    } else {  // si erreur connexion
        statebroker=false;
        if (configSys.DEBUG) {
            DBGN("ECHEC, rc=");
            DBGN(MQTTclient.state());
          }
    }
  return MQTTclient.connected();
}

// ****************************
 /******************************
 ********* SETUP **************
 ******************************/
// ****************************

// force a "absent" les options non installées ( include/pins.h )
void applyHardwareOptions() {
  if (!OPT_SORTIE) hardConfig.typeLED=0;
  if (!OPT_AUDIO) hardConfig.typeAudio=0;
  if (!OPT_BOUTONS) { hardConfig.btn1=false; hardConfig.btn2=false; }
}

void setup() {
  // serial monitor pour debug
 Serial.begin(115200);
 delay(200);
 String infoSys="OK";
 // Eeprom lecture config
 readEConfig();
 createDisplay();   // broche CS selon le cablage enregistré
 // options absentes ( include/pins.h ) : ignorées quel que soit le reglage enregistré
 applyHardwareOptions();
 // ******************** init screen --- Start


 initPrintSystem();
 infoSetup(0,"Start ...");

 // ******************* chargement donnée systémes
 // init systeme de fichiers
 if (!platformFSBegin()) Serial.println("Erreur montage LittleFS");
 // dossier des fichiers de config ( pas toujours créé automatiquement sur ESP32 )
 if (!LittleFS.exists("/config")) LittleFS.mkdir("/config");
   // lecture fichier json dans memoire SPIFFS
   bootLog("===== DEMARRAGE v" _VERSION " raison: "+platformResetReason()+" heap="+String(ESP.getFreeHeap()));
   loadConfigSys(fileconfig, configSys);
   removeOldUI();
   //Activation led si presente
   Led_out();
 //****************** Etpae 5 ** Reseau WIFI
 infoSetup(3," 5");
//MakeName - creation hostname wifi ( avant la connexion pour etre transmis au DHCP )
chipID = platformChipId();
    mdnsName=hardConfig.nom;
    mdnsName +=configSys.hostName;
    mdnsName.toLowerCase();
   // hostname wifi
      idNotif=String(chipID, HEX);
      networkName = mdnsName;
      networkName +="-"+idNotif;
      platformSetHostname(networkName.c_str());
// Connexion WIFI
  wifiMan();
  platformWifiNoSleep();

   // preparation topic
   String l;
   l=hardConfig.nom;
   l.replace(" ", "_");   // enleve les espaces de la chaines
    topicName=BASETOP;
    topicName+="/"+String(_HARDWARE)+"/"+idNotif+"/"+l;
//
// ************************ Etape 4 ** Service reseau
infoSetup(3," 4");
// Debug fsinfo
if (configSys.DEBUG) {
DBG(" Version Matrice : "+String(HARDWARE_TYPE)+" test FC16 "+String(MD_MAX72XX::FC16_HW) );
DBG(msgDebug);
 //info systeme de fichiers
size_t fsTotal,fsUsed;
platformFSInfo(fsTotal,fsUsed);
DBG("info totalbytes : "+String(fsTotal/1024)+" ko");
DBG("info usedbytes : "+String(fsUsed));
}
//************** Services MDNS
serverMDNS(mdnsName);
 // Serveur OTA
Ota(networkName);
// clients reseau : 2 s max pour se connecter ( broker ou box absents )
platformClientTimeout(espClient,2000);
platformClientTimeout(htclient,2000);
//Init MQTT
if (configSys.broker) {
  MQTTclient.setServer(configSys.servbroker, configSys.portbroker);
  MQTTclient.setCallback(MQTTcallback);
  // buffer mqtt
  MQTTclient.setBufferSize(1024);
}
//serveur WEB
//server.on("/Notification",handleNotif); //Gestion des Notifications
 server.on("/Notification",handleNotif); //Gestion des Notifications
 server.on("/Config",handleConfig); //page gestion Options
 server.on("/Options",handleOptions); //page gestion Options
 server.on("/getInfo",handleGetInfo); //page gestion Options
 server.on("/opt", handleRedirectOpt);
server.on("/infos", handleRedirectIN);
server.on("/setup", handleRedirectSE);
server.on("/timer", handleRedirectTI);
server.on("/alarm", handleRedirectAL);
    // server upload file
server.on("/Upload", HTTP_GET, []() {
      if (!webAuth()) return;
      if (!handleFileRead("/upload.html")) {
        server.send(404, "text/plain", "FileNotFound");

      }
    });

server.on("/Upload", HTTP_POST, []() {
      if (!webAuth()) return;   // rien n'a été ecrit ( voir handleFileUpload )
      if (uploadWeb) server.send(200, "text/html", "<html><head><meta charset='utf-8'><meta http-equiv='refresh' content='3; url=/'></head><body><h3>Fichier de l'interface enregistré</h3><p>Retour a l'accueil ...</p></body></html>");
      else server.send ( 200, "text/html", getPage());
    }, handleFileUpload );

server.onNotFound([]() {
      if (!handleFileRead(server.uri())) {
        server.send(404, "text/plain", "FileNotFound");
      }
    });
//server.onNotFound([]() {
//  if (!handleFileRead(server.uri())) {
//    server.send(404, "text/plain", "FileNotFound");
//  }
//});
// en-tetes lus : origine de la demande ( webAuth ) et cache du navigateur ( handleFileRead )
 static const char* hdr[]={"Origin","If-None-Match","X-UI"};
 server.collectHeaders(hdr,(size_t)3);
 server.begin();

//WebSocketsServer
//webSocket.begin();
//webSocket.onEvent(webSocketEvent);
//***************** Etape 3  *******
//options Audio / LED / DHT
// config Sortie AUDIO Si present
  infoSetup(3," 3");
  switch (hardConfig.typeAudio) {
    case 1 : // Buzzer
    {
      // Buzzer
      pinMode(AUDIOPINTX, OUTPUT);
      digitalWrite(AUDIOPINTX, LOW);
      //noTone(AUDIOPINTX);
    }
    break;
    case 2 : // MP3PLAYER
    {

      // liaison serie (pour player )
     audioSerialBegin(pinAudioRx());
     if (!myDFPlayer.begin(mySoftwareSerial,false)) {  //Utilisation de la liaison serie pour communiquer
     Serial.println("Pb communication:");
     Serial.println("1.SVP verifier connexion serie!");
     Serial.println("2.SVP verifier SDcard !");
     // on continue sans audio ( horloge , OTA et interface web restent disponibles )
     hardConfig.typeAudio=0;
     break;
     }
      //Serial.println("DFPlayer Mini En ligne.");
      myDFPlayer.setTimeOut(500); // Définit un temps de time out sur la communication série à 500 ms
      infoSetup(3," 3..");
      //----Controle volume----
      int vol=floor(configSys.volumeAudio*30/100);
      vol=constrain(vol,0,30);
      myDFPlayer.volume(vol);  //Monte le volume à 12 ( valeur de 0 à 30 )
    // ---- indique d'utiliser le player de carte SD interne
      myDFPlayer.outputDevice(DFPLAYER_DEVICE_SD);

    // optionel , permet d'afficher quelques infos
    totalMP3=myDFPlayer.readFileCounts(); //Le nombre total de fichier mp3 sur la carte ( dossier inclus )
    nMP3_1=myDFPlayer.readFileCountsInFolder(1); // dossier 1 , nombre fichier
    // Joue le premier morceau de la liste
    myDFPlayer.playFolder(1,configSys.MP3Start);
    }
    break;
  }
  //************* capteur temperature ( theme HOME )
   homeBegin();
   delay(200);
  //************* boutons
   if (OPT_BOUTONS) {
     bouton1 = new ClickButton(PIN_BTN1, LOW, CLICKBTN_PULLUP);
     bouton2 = new ClickButton(PIN_BTN2, LOW, CLICKBTN_PULLUP);
   }

   //init variable Audio
   notifAudio={0,_MP3START,VOLUME,zoneMsg,false};

   // test photocell ( uniquement si option installée )
   _photocell = OPT_PHOTOCELL ? isPhotocell() : false;
   if (configSys.DEBUG) Serial.println("presence photocell : "+String(_photocell));
   // pas de photocellule detectée : LUM n'est pas modifié ( lumAuto utilise alors l'intensité fixe ) ,
   // elle peut encore etre detectée plus tard si le demarrage a eu lieu dans le noir ( voir loop )
   //***************** Etape 2  *******
   //  TIME
     infoSetup(3," 2");
 // recuperation info temps ( SNTP natif , fuseau avec heure ete/hiver )
  platformTimeSyncCallback(onTimeSync);
  startNTP();
   bool s=true;
   String MsgInfo;
   byte cpttime=0;
   ntpOK=false;
while(!ntpSyncEvent && cpttime<TEMPONTP) {
   MsgInfo=(s ? " 2" : " 2 .");
   infoSetup(3,MsgInfo);
   s=!s;
   cpttime++;
   if (configSys.DEBUG) Serial.print(String(cpttime)+" - ");
   delay(1000);
 }
if (ntpSyncEvent) {
  handleTimeSync();
  if (configSys.DEBUG) Serial.println("time ok :"+String(now())+" offset :"+String(currentOffset)+" minutes");
}
else {
  // pas bloquant : la synchro SNTP continue en tache de fond , l'heure se mettra a jour seule
  if (configSys.DEBUG) Serial.println("Erreur synchro serveur temps");
  infoSetup(2," 2");
  infoSys="Erreur synchro Horloge - ";
}
// historique
loadHisto(fileHist,histNotif );

//***************** Etape 1  *******
//  Configuration Matrices
  infoSetup(3," 1");
  //ZONES
 // init variable  - Assignation zone
 _spaceChar = 1;
// variable par defaut pour calcul des Zones
int Start,End,WZN;
// verification si Zone ok
if (hardConfig.maxDisplay<hardConfig.zoneTime) {
    hardConfig.zoneTime=hardConfig.maxDisplay;
    hardConfig.XL=false;
  }
if (hardConfig.XL) {
        ZonesWide[0]= hardConfig.zoneTime;
        ZonesWide[1]= hardConfig.zoneTime;
        xl=2;
    }
else {
    ZonesWide[0]= hardConfig.zoneTime;
    xl=1;
}
if (configSys.DEBUG) Serial.println("valeur xl = "+String(xl));
_maxZones=xl;
// limite le nombre de zones message à la taille des tableaux (MAX zones au total)
if (hardConfig.maxZonesMsg > MAX-xl) hardConfig.maxZonesMsg = MAX-xl;

_maxDisplayMsg=hardConfig.maxDisplay-xl*hardConfig.zoneTime;
DBG("Display dispo pour notif : "+String(_maxDisplayMsg));
if (_maxDisplayMsg > 0 && hardConfig.maxZonesMsg>0) {
    WZN = floor(_maxDisplayMsg/hardConfig.maxZonesMsg );
    for (int i=xl;i<hardConfig.maxZonesMsg+xl-1;i++)
        {
     ZonesWide[i]=WZN;

     _maxZones++;
     DBG("Zone dans boucle index : "+String(i));
      }
  // la derniére zone prend ce qu'il reste
  if (hardConfig.maxZonesMsg>=1)  {
    ZonesWide[_maxZones]=hardConfig.maxDisplay-(hardConfig.maxZonesMsg-1)*WZN-xl*( hardConfig.zoneTime);
     _maxZones++;
     DBG("Zone finale "+String(_maxZones)+" taille = "+String(ZonesWide[_maxZones-1]));
    }
  }

  //Largeur des zones enregistré par défaut
  for (int i=0;i<MAX;i++)
  {
    Zones[i]=i;
    ZWP[i]=ZonesWide[i];
    DBG("Zone "+String(i+1)+" taille = "+String(ZonesWide[i]));
  }
  DBG("Nombre Zones à créé  ="+String(_maxZones));
// Zones perso si existe
if (hardConfig.perso) {
  DBG("mode perso");
  for (int i=0;i<MAX;i++) {
    // index de zone invalide -> ordre par defaut
    Zones[i]=(hardConfig.ZP[i] < MAX) ? hardConfig.ZP[i] : i;
     DBG("zones perso "+String(Zones[i]));
  }
}
// ajustement des zones avant création
  zoneTime=Zones[Time_Lo];
  zoneXL_L=Zones[Time_Lo];
  zoneXL_H=Zones[Time_Up];
  if (hardConfig.XL) zoneMsg=Zones[ZN_1];
  else zoneMsg=Zones[Time_Up];
  // test zones
 DBG("zone time "+String( zoneTime));
 DBG("zone XL L "+String( zoneXL_L));
 DBG("zone XL H "+String( zoneXL_H));
 DBG("zone msg "+String( zoneMsg));
 //test acces internet
testnet();
//****************************
// Etape finale
// ajustement matrices
infoSetup(3," 0");
// Selon modele des matrices - inversion de l'affichage ( true si Generic ou Parola )
invertUpperZone = (HARDWARE_TYPE == MD_MAX72XX::GENERIC_HW || HARDWARE_TYPE == MD_MAX72XX::PAROLA_HW);
//init Zones
for (int i=0;i<MAX;i++) {
  ZWP[i]=ZonesWide[Zones[i]];
}
// initialisation des Zones pour affichage zones et horloge
  applyMatrixType();
  P.begin(_maxZones);
  configSys.intensity=lumAuto();
  P.setIntensity(configSys.intensity);
  if (_maxZones==1) {
      P.setZone(zoneXL_L , 0, hardConfig.maxDisplay-1);
  }
  else {
    //Largeur zone perso enregistré
  for (int i=0;i<7;i++)
  {
     if (configSys.DEBUG) Serial.println("Zone Perso creation "+String(i)+" taille = "+String(ZWP[i]));
  }
  //
  Start=0;
  for (int i=0;i<_maxZones;i++)
      {
    End=Start+ZWP[i];
    if (configSys.DEBUG) Serial.println("Creation Zone : "+String(i)+" de "+String(Start)+" a "+String(End));
    P.setZone( i, Start, End - 1);
    Start=End;
    }

  }
  uint16_t S,E;
  // verification Zone
  if (configSys.DEBUG) {
  for (int j=0;j<_maxZones;j++)
  {
  P.getDisplayExtent(j,S,E);
  DBG("Zone : "+String(j)+" colonne : "+String(S)+" à "+String(E));
  }
  }
  // police de caractére à afficher
  //P.setFont(numeric7SegXL);
  P.setCharSpacing(_spaceChar); // espacement caractére
  // Selon type module inversion ou non de la zone supérieur
  if (invertUpperZone && hardConfig.XL)
  {
    P.setZoneEffect(zoneXL_L , true, PA_FLIP_UD);
    P.setZoneEffect(zoneXL_H , true, PA_FLIP_LR);
  }
  /*
   * inversion
  P.setZoneEffect(zoneXL_L , true, PA_FLIP_LR);
  P.setZoneEffect(zoneXL_L , true, PA_FLIP_UD);
  P.setZoneEffect(zoneXL_H , true, PA_FLIP_UD);
  P.setZoneEffect(zoneXL_H, true, PA_FLIP_LR);
  zoneTime=Zones[Time_Up];
  zoneXL_L=Zones[Time_Up];
  zoneXL_H=Zones[Time_Lo];
*/
//animation par defaut PAC
P.setSpriteData(pacman1, W_PMAN1, F_PMAN1,pacman2, W_PMAN2, F_PMAN2);   // chargement animation en memoire

//prepa zone horloge
configSys.intensity=lumAuto();
//LuN=configSys.intensity;
if (_maxZones==xl) zoneMsg=zoneTime;
displayClock();
//fin setup
infoSys +=" IP : ";
infoSys += WiFi.localIP().toString();
displayNotif(infoSys);
//lecture temp et init capteur
GetTemp();
}
//********* Fin SETUP


void finNotif() {
  if (AUDIONOTIF) {
    audio('S');
    DBG("fin music");
  }
  cmdLED(configSys.LED);
}




void loop() {
  static bool XLZoneTest=true;
  static bool disClock=false;
  static uint32_t  lastTime = 0; // millis() memory
  static uint32_t  lastTimeLumAuto = 0; // millis() memory
  static uint32_t  lastTimePrintDHT= 0; // millis() system / synchro
  static uint32_t  lastTimeMqtt= 0; // millis() system / synchro
  static uint32_t  tempoBox= 0; // tempo pour envoie update vers box
  static uint32_t  tempoCheck= 0; // tempo ntp
  static bool flasher = false;  // seconds passing flasher
  static uint32_t  startAudio;
  static bool dispNotif=false;
  static bool dispNotiffx=false;
   //  ****** Page WEb :   traite les requetes http et ws
  server.handleClient();
  //webSocket.loop();  // ecoute websocket
  ArduinoOTA.handle(); // ecoute OTA
  if (otaReboot) rebootNow(__LINE__);

  // synchro NTP recue en tache de fond ?
  handleTimeSync();
  // synchro manuelle sans reponse
  if (manualSync && millis()-manualSyncStart > TEMPONTP*1000UL) {
    manualSync=false;
    displayNotif("Erreur",zoneTime,9);
  }
  // effet LED en cours
  ledFxUpdate();
  // mDNS ( ESP8266 )
  platformMdnsUpdate();

  //tmpo
   if (millis() - lastTime >= 1000)
    {
      lastTime = millis();
      flasher = !flasher;
      // photocellule non detectée au demarrage ( piece dans le noir ? ) : nouvel essai toutes les 30 s
      if (OPT_PHOTOCELL && !_photocell) {
        static uint8_t photoTick=0;
        if (++photoTick>=30) {
          photoTick=0;
          int v=0;
          for (int i=0;i<3;i++) v+=platformAnalogRead(PINAUTO_LUM);
          if (v/3 > 12) {
            _photocell=true;
            bootLog("PHOTOCELLULE detectee ( valeur "+String(v/3)+" )");
            if (configSys.HA && MQTTclient.connected()) MQTTconfig();   // ajoute l'interrupteur lum dans Home Assistant
          }
        }
      }
      if (minuteur>0 && !CRStop) {
              minuteur--;
              if (minuteur>=0 && minuteur<5) CR=true;
     }

    }
    // photocell
    if (configSys.LUM)  {
       if (millis() - lastTimeLumAuto >= (configSys.tempoAutoLum*1000))
        //if (millis() - lastTimeLumAuto >= 20000)
          {
          lastTimeLumAuto = millis();
          configSys.intensity=lumAuto();
        }
    }
     //ddht
     if (configSys.DHT && configSys.HOR && _dht) {
     if (millis() - lastTimePrintDHT >= (configSys.tempDDHT*60*1000))
      {
        lastTimePrintDHT = millis();
        displayDHT();
      }
     }

     // ***********  Gestion bouton
   if (hardConfig.btn1 && bouton1) {
     // etat bouton
      bouton1->Update();
      // Sauvegarde de la valeur dans la variable click
     if (bouton1->clicks != 0) {
       clic = bouton1->clicks;
        if (configSys.DEBUG) Serial.println("Valeur bouton 1 ="+String(configSys.btn1)+" , Valeur du clic ="+String(clic));
     BoutonAction(1,clic);
     clic=0;
     }
   }
   if (hardConfig.btn2 && bouton2) {
     // etat bouton
      bouton2->Update();
      // Sauvegarde de la valeur dans la variable click
     if (bouton2->clicks != 0) {
       clic = bouton2->clicks;
        if (configSys.DEBUG) Serial.println("Valeur bouton 2 ="+String(configSys.btn2)+" , Valeur du clic ="+String(clic));
     BoutonAction(2,clic);
     clic=0;
     }
   }

//********************************

//********************************
// Affichage display *************
// *******************************
P.displayAnimate();
 //*************************
 // gestion des zones
 //*************************
 for (int i=0;i<_maxZones;i++) {
   //test si zone xl et zone haute
   if (!hardConfig.XL || i!=zoneXL_H ) {
  // debut traitement zone libre
   if (P.getZoneStatus(i)) {
      if (!Notification[i].Alert)
        {
           if (i==zoneTime) {
             //**********************
             // Mode affichage horloge
             //**********************
             dispNotif=false;
           // affichage horloge si different de fix
           if (Notification[zoneTime].type!=2 ) {
              P.setIntensity(zoneTime,configSys.intensity);
              if (hardConfig.XL) P.setIntensity(zoneXL_H,configSys.intensity);
              displayClock();
              getFormatClock(msgL, flasher);
              if (hardConfig.XL) createHStringXL(msgH, msgL);
          }
        } // fin test zone horloge
      } // fin display horloge
else
    {
      // affichage des notifications
     
      DBG("notif boucle zone ="+String(i)+" msg ="+String(Notification[i].Notif));
      dispNotif=true;
      if (Notification[i].fxIn==14 || Notification[i].fxOut==14) {
            P.setSpriteData(sprite[Notification[i].AnIn].data, sprite[Notification[i].AnIn].width, sprite[Notification[i].AnIn].frames,  //intro sprite
              sprite[Notification[i].AnOut].data, sprite[Notification[i].AnOut].width, sprite[Notification[i].AnOut].frames); // exit sprite
            }
      P.displayClear(i);
        P.setIntensity(i,Notification[i].intensity);
      if (configSys.DEBUG) {
        DBG("********************** Debug display notif ***************");
        DBG("intensite zone : "+String(i)+" val: "+String(Notification[i].intensity));
        DBG("intensite LuN: "+String(LuN));
      }
    // Si mode XL
    if (hardConfig.XL && i==zoneTime) {
        DBG("mode XL");
        //prepa zone superieur
        P.displayClear(zoneXL_H);
        P.setIntensity(zoneXL_H,Notification[zoneTime].intensity);
        // Chargement police Double
        P.setFont(zoneXL_L, BigFontLower);
        P.setFont(zoneXL_H, BigFontUpper);
        //chargement et preparation de l'affichage notification
        if (invertUpperZone)
          {
            textPosition_t position;
            P.displayZoneText(zoneXL_L, Notification[zoneTime].Notif, Notification[zoneTime].pos, Notification[zoneTime].speed, Notification[zoneTime].pause, effect[Notification[zoneTime].fxIn],effect[Notification[zoneTime].fxIn]);
            if (Notification[zoneTime].pos==PA_LEFT) position=PA_RIGHT;
            else position=PA_LEFT;
            P.displayZoneText(zoneXL_H,Notification[zoneTime].Notif, position, Notification[zoneTime].speed,Notification[zoneTime].pause, effect[28-Notification[zoneTime].fxIn], effect[28-Notification[zoneTime].fxIn]);
          }
          else
          {
            byte fi,fo;
            //inversion effet pour type INFO
            if (Notification[zoneTime].type==1 ) {
                fi=Notification[zoneTime].fxOut;
                fo=Notification[zoneTime].fxIn;
            } else {
                fo=Notification[zoneTime].fxOut;
                fi=Notification[zoneTime].fxIn;
            }
           P.displayZoneText(zoneXL_H,Notification[zoneTime].Notif,Notification[zoneTime].pos,Notification[zoneTime].speed, Notification[zoneTime].pause,effect[fi], effect[fo]);
           P.displayZoneText(zoneXL_L,Notification[zoneTime].Notif,Notification[zoneTime].pos,Notification[zoneTime].speed, Notification[zoneTime].pause,effect[Notification[zoneTime].fxIn], effect[Notification[zoneTime].fxOut]);
          }
          // Affichage synchronisé
          P.synchZoneStart();
          P.displayReset(zoneXL_H);
        }   // fin notif XL
        else {
        // affichage simple
          P.setFont(i, ExtASCII);
          P.displayZoneText(i,Notification[i].Notif,Notification[i].pos, Notification[i].speed,Notification[i].pause, effect[Notification[i].fxIn], effect[Notification[i].fxOut]);
          }
      // fin de préparation pour affichage suivant
        P.displayReset(i);
        if ( Notification[i].cycle > 1 ) Notification[i].cycle--;
        else Notification[i].Alert=false;
     } // fin display notif
    //************ fin notif -sur zone fx led OFF si ON
     if ( i==nzofx && dispNotiffx && notifLed.fx==1 && !configSys.LED) {
          cmdLED(false,0);
          notifLed.fx=0;
          dispNotiffx=false;
          if (configSys.DEBUG) Serial.println("fin notif fx");
     }
   } // fin zone innactif
  else  // zone en cours
    {
      //*************************
      //***** Gestion notif Audio
      //*************************
      if (i==notifAudio.nzo && notifAudio.fx>0 && hardConfig.typeAudio==1)
      {
        if (i==zoneTime && dispNotif ) rtttl::play();
        else if (i!=zoneTime) rtttl::play();
      }
      // debut message avec effet
      if (i==nzofx && notifLed.fx==1 && !dispNotiffx) {
        if (configSys.DEBUG) Serial.println("debut notif fx");
        dispNotiffx=true;}
    } // fin zone en lecture
  } // if XL
  // mode auto lum pour fix 
  if (Notification[i].type==2 && configSys.LUM) P.setIntensity(i,configSys.intensity);
  } // fin boucle for
//********************************
// service MQTT
// Verifie connexion serveur MQTT
if (configSys.broker) {
    if (!MQTTclient.connected()) {
        long nowmqtt = millis();
        if (nowmqtt - lastReconnectAttempt >= 30000) {
        lastReconnectAttempt = nowmqtt;
        // Attempt to reconnect
        if (MQTTconnect()) lastReconnectAttempt = 0;

      }
  } else {
      // Client connected  - ecoute MQTT active
      MQTTclient.loop();
      }
    }
    // si broker actif
    if (configSys.broker && MQTTclient.connected())  {
         if (millis() - lastTimeMqtt >= (configSys.tempobroker*1000))
          {
            DBG("tempo broker : "+String(configSys.tempobroker*1000));
            lastTimeMqtt = millis();
            MQTTsend();
          }
    }

    // Alarme ( une seule fois par minute programmée )
    static time_t lastAlarm = 0;
    if (configSys.REV) {
      if (hour()==configSys.timeREV[0]) {
        if (minute()==configSys.timeREV[1]) {
          if (second() <5 && second() >0 && now() - lastAlarm > 60) {
            lastAlarm = now();
            alarme();
          }
        }
      }
    }

    // AutoOn - display horloge
    if (configSys.hoo) {
      if (hour()==configSys.horon[0]) {
        if (minute()==configSys.horon[1]) {
          if (second() <5 && second() >0 ) {  configSys.HOR=true; }
        }
      }
    }
        // AutoOnff- display horloge
    if (configSys.hoo) {
      if (hour()==configSys.horoff[0]) {
        if (minute()==configSys.horoff[1]) {
          if (second() <5 && second() >0 ) {  configSys.HOR=false; }
        }
      }
    }

    if (configSys.box && sendBox) {
      long nowbox = millis();
      if (tempoBox==0) tempoBox = nowbox;
      if ((nowbox - tempoBox) >=750) {
        ToBox(configSys.URL_Update);
        tempoBox=0;
        sendBox=false;
      }
    }

    if (checkntp) {
      long nowCheck = millis();
      if (tempoCheck==0) tempoCheck = nowCheck;
      if ((nowCheck - tempoCheck) >=1000) {
        checkTime();
        tempoCheck=0;
        checkntp=false;
      }
    }

    // sauvegardes differées
    if (configDirty && millis()-configDirtyAt >= SAVE_CONFIG_DELAY) {
      configDirty=false;
      saveConfigSys(fileconfig,createJson(configSys,true));
      DBG("config enregistrée");
    }
    if (histoDirty && millis()-histoDirtyAt >= SAVE_HISTO_DELAY) {
      histoDirty=false;
      saveHisto(fileHist,createHisto(histNotif));
      DBG("historique enregistré");
    }

    if (espreboot) {
      delay(500);
      rebootNow(__LINE__);
    }

} // fin loop
//chargement
// destination d'un fichier de l'interface web envoyé par /Upload ( "" = refusé )
// index.html.gz , favicon.ico ... a la racine
String webUploadPath(String name) {
  int sl=name.lastIndexOf('/');
  if (sl>=0) name=name.substring(sl+1);
  sl=name.lastIndexOf('\\');
  if (sl>=0) name=name.substring(sl+1);
  if (name.length()==0 || name.length()>40 || name.indexOf("..")>=0 || name.startsWith(".")) return "";
  String ln=name; ln.toLowerCase();
  if (ln.startsWith("config") || ln.startsWith("bootlog") || ln.startsWith("historique")) return "";
  if (ln.endsWith(".html.gz") || ln.endsWith(".html") || ln.endsWith(".ico") || ln.endsWith(".png")) return "/"+name;
  return "";
}

void handleFileUpload() {
  if (configSys.DEBUG)  Serial.println("fonction file upload");
  HTTPUpload& upload = server.upload();
  if (configSys.DEBUG)  Serial.println(upload.status);
  if (upload.status == UPLOAD_FILE_START) {
    String filecfg = upload.filename;
    uploadWeb=false;
    // mot de passe absent ou faux : fichier ignoré , la reponse 401 est envoyée a la fin
    if (hardConfig.adminPass[0] && !server.authenticate(www_username, hardConfig.adminPass)) return;
    if (filecfg.endsWith(".json")) {
      filecfg = fileconfig;
      DBG("handleFileUpload Name: "+filecfg);
      fsUploadFile = LittleFS.open(filecfg, "w");
      }
    else {
      // fichiers de l'interface web : mise a jour sans toucher a la config , sans redemarrage
      String web=webUploadPath(filecfg);
      if (web.length()) {
        DBG("handleFileUpload web: "+web);
        uploadWeb=true;
        fsUploadFile = LittleFS.open(web, "w");
      }
    }
      filecfg = String();
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    //Serial.print("handleFileUpload Data: "); Serial.println(upload.currentSize);
    if (fsUploadFile) {
      fsUploadFile.write(upload.buf, upload.currentSize);
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (fsUploadFile) {
      fsUploadFile.close();
      if (!uploadWeb) {
        configDirty=false;   // ne pas ecraser le fichier recu
        espreboot=true;
      }
    }
    DBG("handleFileUpload Size: "+String(upload.totalSize));
  }
}

// Affichage des pages WEB
//********************* Page web
String getContentType(String filename){
  if (server.hasArg("download")) return "application/octet-stream";
  else if(filename.endsWith(".html")) return "text/html";
  else if (filename.endsWith(".htm")) return "text/html";
  else if(filename.endsWith(".css")) return "text/css";
  else if(filename.endsWith(".js")) return "application/javascript";
  else if(filename.endsWith(".ico")) return "image/x-icon";
  else if(filename.endsWith(".gz")) return "application/x-gzip";
  else if (filename.endsWith(".xml")) return "text/xml";
  else if (filename.endsWith(".png")) return "image/png";
  return "text/plain";
}

bool handleFileRead(String path){  // send the right file to the client (if it exists)
  DBG("handleFileRead: " + path);
  // fichiers de configuration ( mots de passe ) : jamais servis par le web
  String lp=path;
  lp.toLowerCase();
  lp.replace("\\","/");
  while (lp.indexOf("//")>=0) lp.replace("//","/");
  if (lp.indexOf("..")>=0 || lp.startsWith("/config") || lp.startsWith("/./config")) {
    DBG("\tAcces refuse: " + path);
    return false;
  }
  if(path.endsWith("/")) path += _pagehtml;           // If a folder is requested, send the index file
  String contentType = getContentType(path);             // Get the MIME type
  String pathWithGz = path + ".gz";
  if(LittleFS.exists(pathWithGz) || LittleFS.exists(path)){  // If the file exists, either as a compressed archive, or normal
    if(LittleFS.exists(pathWithGz))                          // If there's a compressed version available
      path += ".gz";                                         // Use the compressed version
    File file = LittleFS.open(path, "r");                    // Open the file
    // cache du navigateur : icone gardée 7 jours , pages revalidées ( 304 si inchangées )
    String etag="\""+String((uint32_t)file.size(),HEX)+"-"+String((uint32_t)file.getLastWrite(),HEX)+"\"";
    server.sendHeader("ETag",etag);
    server.sendHeader("Cache-Control",path.endsWith(".ico") ? "max-age=604800" : "no-cache");
    if (server.header("If-None-Match")==etag) server.send(304,contentType,"");
    else server.streamFile(file, contentType);    // Send it to the client
    file.close();                                          // Close the file again
    DBG(String("\tSent file: ") + path);
    return true;
  }
  DBG(String("\tFile Not Found: ") + path);
  return false;                                          // If the file doesn't exist, return false
}

String getPage() {
  String page = "<html lang=fr-FR><head><meta http-equiv='refresh' content='10; url=/'/>";
  page += "<title>upload</title><meta charset='utf-8'>";
  page += "<style> body { background-color: #fffff; font-family: Arial, Helvetica, Sans-Serif; Color: #000088; }</style>";
  page += "</head><body><h3>Le fichier à bien été enregistré</h3>";
  page += "<p>Le notif'heure a bien enregistré votre fichier  - Merci d'atendre le reboot pour la prise en compte </p>";
  page += "<p>Vous pouvez cliquer sur ce lien , pour retourner sur l' <a href='/infos'>Accueil</a> .</p>";
  
  page += "</body></html>";

  return page;
}
