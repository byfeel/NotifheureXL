
// **********************************************
//***********************************************
//*********** NOTIFHEURE XL *********************
//***********************************************
//***********************************************
// *********  Byfeel 2019 ***********************
// **********************************************
#define ARDUINOJSON_USE_LONG_LONG 1
#define _VERSION "2.2.1"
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
#define LED_OUT 0  // 0 aucune , 1 Led interne , 2 relais , 3 Ring neopixel , 4 relais actif a l'etat bas
#define AUDIO_OUT 0 // 0 aucun , 1 buzzer , 2 MP3player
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
#define TOPIC_STATE "/state"
#define TOPIC_REGLAGES "/reglages"   // reglages non secrets , retenu , lecture seule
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
// melodies RTTTL : gardées en flash ( PROGMEM ) , copiées dans rtttlBuf au moment de jouer ( voir audio() )
// ESP8266 : environ 4,7 Ko de memoire vive gagnés
static const char MUS_00[] PROGMEM = "";
static const char MUS_01[] PROGMEM = "MissionImp:d=16,o=6,b=95:32d,32d#,32d,32d#,32d,32d#,32d,32d#,32d,32d,32d#,32e,32f,32f#,32g,g,8p,g,8p,a#,p,c7,p,g,8p,g,8p,f,p,f#,p,g,8p,g,8p,a#,p,c7,p,g,8p,g,8p,f,p,f#,p,a#,g,2d,32p,a#,g,2c#,32p,a#,g,2c,a#5,8c,2p,32p,a#5,g5,2f#,32p,a#5,g5,2f,32p,a#5,g5,2e,d#,8d";
static const char MUS_02[] PROGMEM = "StarWars:d=4,o=5,b=45:32p,32f#,32f#,32f#,8b.,8f#.6,32e6,32d#6,32c#6,8b.6,16f#.6,32e6,32d#6,32c#6,8b.6,16f#.6,32e6,32d#6,32e6,8c#.6,32f#,32f#,32f#,8b.,8f#.6,32e6,32d#6,32c#6,8b.6,16f#.6,32e6,32d#6,32c#6,8b.6,16f#.6,32e6,32d#6,32e6,8c#6";
static const char MUS_03[] PROGMEM = "Indiana:d=4,o=5,b=250:e,8p,8f,8g,8p,1c6,8p.,d,8p,8e,1f,p.,g,8p,8a,8b,8p,1f6,p,a,8p,8b,2c6,2d6,2e6,e,8p,8f,8g,8p,1c6,p,d6,8p,8e6,1f.6,g,8p,8g,e.6,8p,d6,8p,8g,e.6,8p,d6,8p,8g,f.6,8p,e6,8p,8d6,2c6";
static const char MUS_04[] PROGMEM = "PinkPante:d=4,o=6,b=100:8g_5,2a5,8b5,2c,8g_5,8a5,8b5,8c,8f,8e,8a5,8c,8e,2d_,16d,16c,16a5,8g5,1a5,8g_5,2a5,8b5,2c,8g_5,8a5,8b5,8c,8f,8e,8c,8e,8a,1g_,8g_5,2a5,8b5,2c,16g_5,8a5,8b5,8c,8f,8e,8a5,8c,8e,2d_,8d,16c,16a5";
static const char MUS_05[] PROGMEM = "AdamsFami:d=4,o=6,b=127:8c,f,8a,f,8c,b5,2g,8f,e,8g,e,8e5,a5,2f,8c,f,8a,f,8c,b5,2g,8f,e,8c,d,8e,1f,8c,8d,8e,8f,1p,8d,8e,8f_,8g,1p,8d,8e,8f_,8g,p,8d,8e,8f_,8g,p,c,8e,1f";
static const char MUS_06[] PROGMEM = "TheExo:d=4,o=6,b=160:8e5,8a5,8e5,8b5,8e5,8g5,8a5,8e5,8c,8e5,8d,8e5,8b5,8c,8e5,8a5,8e5,8b5,8e5,8g5,8a5,8e5,8c,8e5,8d,8e5,8b5,8c";
static const char MUS_07[] PROGMEM = "The_Simpsons:d=4,o=5,b=160:c.6,e6,f#6,8a6,g.6,e6,c6,8a,8f#,8f#,8f#,2g,8p,8p,8f#,8f#,8f#,8g,a#.,8c6,8c6,8c6,c6";
static const char MUS_08[] PROGMEM = "tetris:d=4,o=5,b=160:e6,8b,8c6,8d6,16e6,16d6,8c6,8b,a,8a,8c6,e6,8d6,8c6,b,8b,8c6,d6,e6,c6,a,2a,8p,d6,8f6,a6,8g6,8f6,e6,8e6,8c6,e6,8d6,8c6,b,8b,8c6,d6,e6,c6,a,a";
static const char MUS_09[] PROGMEM = "Arkanoid:d=4,o=5,b=140:8g6,16p,16g.6,2a#6,32p,8a6,8g6,8f6,8a6,2g6";
static const char MUS_10[] PROGMEM = "mario:d=4,o=5,b=100:16e6,16e6,32p,8e6,16c6,8e6,8g6,8p,8g,8p,8c6,16p,8g,16p,8e,16p,8a,8b,16a#,8a,16g.,16e6,16g6,8a6,16f6,8g6,8e6,16c6,16d6,8b,16p,8c6,16p,8g,16p,8e,16p,8a,8b,16a#,8a,16g.,16e6,16g6,8a6,16f6,8g6,8e6,16c6,16d6,8b,8p,16g6,16f#6,16f6,16d#6,16p,16e6,16p,16g#,16a,16c6,16p,16a,16c6,16d6,8p,16g6,16f#6,16f6,16d#6,16p,16e6,16p,16c7,16p,16c7,16c7,p,16g6,16f#6,16f6,16d#6,16p,16e6,16p,16g#,16a,16c6,16p,16a,16c6,16d6,8p,16d#6,8p,16d6,8p,16c6";
static const char MUS_11[] PROGMEM = "Xfiles:d=4,o=5,b=125:e,b,a,b,d6,2b.,1p,e,b,a,b,e6,2b.,1p,g6,f#6,e6,d6,e6,2b.,1p,g6,f#6,e6,d6,f#6,2b.,1p,e,b,a,b,d6,2b.,1p,e,b,a,b,e6,2b.,1p,e6,2b.";
static const char MUS_12[] PROGMEM = "AxelF:d=4,o=5,b=125:32p,8g,8p,16a#.,8p,16g,16p,16g,8c6,8g,8f,8g,8p,16d.6,8p,16g,16p,16g,8d#6,8d6,8a#,8g,8d6,8g6,16g,16f,16p,16f,8d,8a#,2g,p,SS,16f6,8d6,8c6,8a#,g,8a#.,16g,16p,16g,8c6,8g,8f,g,8d.6,16g,16p,16g,8d#6,8d6,8a#,8g,8d6,8g6,16g,16f,16p,16f,8d,8a#,2g";
static const char MUS_13[] PROGMEM = "PacMan:b=160:32b,32p,32b6,32p,32f#6,32p,32d#6,32p,32b6,32f#6,16p,16d#6,16p,32c6,32p,32c7,32p,32g6,32p,32e6,32p,32c7,32g6,16p,16e6,16p,32b,32p,32b6,32p,32f#6,32p,32d#6,32p,32b6,32f#6,16p,16d#6,16p,32d#6,32e6,32f6,32p,32f6,32f#6,32g6,32p,32g6,32g#6,32a6,32p,32b.6";
static const char MUS_14[] PROGMEM = "Dambuste:d=4,o=5,b=63:4f6,8a#6,8f6,8f6,16d#6,16d6,8d#6,8f6,4d6,8f6,8d6,8d6,16c6,16a#,8a,8c6,8a#.,16c6,8d6,8g6,8f.6,16d6,4f6,8c6,8f6,16g6,16a6,8a#6,4a6,4p";
static const char MUS_15[] PROGMEM = "Muppets:d=4,o=5,b=250:c6,c6,a,b,8a,b,g,p,c6,c6,a,8b,8a,8p,g.,p,e,e,g,f,8e,f,8c6,8c,8d,e,8e,8e,8p,8e,g,2p,c6,c6,a,b,8a,b,g,p,c6,c6,a,8b,a,g.,p,e,e,g,f,8e,f,8c6,8c,8d,e,8e,d,8d,c";
static const char MUS_16[] PROGMEM = "Bond:d=4,o=5,b=80:32p,16c#6,32d#6,32d#6,16d#6,8d#6,16c#6,16c#6,16c#6,16c#6,32e6,32e6,16e6,8e6,16d#6,16d#6,16d#6,16c#6,32d#6,32d#6,16d#6,8d#6,16c#6,16c#6,16c#6,16c#6,32e6,32e6,16e6,8e6,16d#6,16d6,16c#6,16c#7,c.7,16g#6,16f#6,g#.6";
static const char MUS_17[] PROGMEM = "TakeOnMe:d=4,o=4,b=160:8f#5,8f#5,8f#5,8d5,8p,8b,8p,8e5,8p,8e5,8p,8e5,8g#5,8g#5,8a5,8b5,8a5,8a5,8a5,8e5,8p,8d5,8p,8f#5,8p,8f#5,8p,8f#5,8e5,8e5,8f#5,8e5,8f#5,8f#5,8f#5,8d5,8p,8b,8p,8e5,8p,8e5,8p,8e5,8g#5,8g#5,8a5,8b5,8a5,8a5,8a5,8e5,8p,8d5,8p,8f#5,8p,8f#5,8p,8f#5,8e5,8e5";
static const char MUS_18[] PROGMEM = "A-Team:d=8,o=5,b=125:4d#6,a#,2d#6,16p,g#,4a#,4d#.,p,16g,16a#,d#6,a#,f6,2d#6,16p,c#.6,16c6,16a#,g#.,2a#";
static const char MUS_19[] PROGMEM = "TopGun:d=4,o=4,b=31:32p,16c#,16g#,16g#,32f#,32f,32f#,32f,16d#,16d#,32c#,32d#,16f,32d#,32f,16f#,32f,32c#,16f,d#,16c#,16g#,16g#,32f#,32f,32f#,32f,16d#,16d#,32c#,32d#,16f,32d#,32f,16f#,32f,32c#,g#";
static const char MUS_20[] PROGMEM = "Smurfs:d=32,o=5,b=200:4c#6,16p,4f#6,p,16c#6,p,8d#6,p,8b,p,4g#,16p,4c#6,p,16a#,p,8f#,p,8a#,p,4g#,4p,g#,p,a#,p,b,p,c6,p,4c#6,16p,4f#6,p,16c#6,p,8d#6,p,8b,p,4g#,16p,4c#6,p,16a#,p,8b,p,8f,p,4f#";
static const char MUS_21[] PROGMEM = "Entertainer:d=4,o=5,b=140:8d,8d#,8e,c6,8e,c6,8e,2c.6,8c6,8d6,8d#6,8e6,8c6,8d6,e6,8b,d6,2c6,p,8d,8d#,8e,c6,8e,c6,8e,2c.6,8p,8a,8g,8f#,8a,8c6,e6,8d6,8c6,8a,2d6";
static const char MUS_22[] PROGMEM = "Looney:d=4,o=5,b=140:32p,c6,8f6,8e6,8d6,8c6,a.,8c6,8f6,8e6,8d6,8d#6,e.6,8e6,8e6,8c6,8d6,8c6,8e6,8c6,8d6,8a,8c6,8g,8a#,8a,8f";
static const char MUS_23[] PROGMEM = "20thCenFox:d=16,o=5,b=140:b,8p,b,b,2b,p,c6,32p,b,32p,c6,32p,b,32p,c6,32p,b,8p,b,b,b,32p,b,32p,b,32p,b,32p,b,32p,b,32p,b,32p,g#,32p,a,32p,b,8p,b,b,2b,4p,8e,8g#,8b,1c#6,8f#,8a,8c#6,1e6,8a,8c#6,8e6,1e6,8b,8g#,8a,2b";
static const char MUS_24[] PROGMEM = "GoodBad:d=4,o=5,b=56:32p,32a#,32d#6,32a#,32d#6,8a#.,16f#.,16g#.,d#,32a#,32d#6,32a#,32d#6,8a#.,16f#.,16g#.,c#6,32a#,32d#6,32a#,32d#6,8a#.,16f#.,32f.,32d#.,c#,32a#,32d#6,32a#,32d#6,8a#.,16g#.,d#";
static const char MUS_25[] PROGMEM = "BackToTh:d=4,o=6,b=180:2c,8b5,8a5,b5,a5,g5,1a5,p,d,2c,8b5,8a5,b5,a5,g5,1a5";
const char* const buzMusic[] = {MUS_00,MUS_01,MUS_02,MUS_03,MUS_04,MUS_05,MUS_06,MUS_07,MUS_08,MUS_09,MUS_10,MUS_11,MUS_12,MUS_13,MUS_14,MUS_15,MUS_16,MUS_17,MUS_18,MUS_19,MUS_20,MUS_21,MUS_22,MUS_23,MUS_24,MUS_25};
#define RTTTL_BUF 447   // taille de la plus longue melodie + 1
static_assert(sizeof(MUS_00)<=RTTTL_BUF && sizeof(MUS_01)<=RTTTL_BUF && sizeof(MUS_02)<=RTTTL_BUF && sizeof(MUS_03)<=RTTTL_BUF && sizeof(MUS_04)<=RTTTL_BUF && sizeof(MUS_05)<=RTTTL_BUF && sizeof(MUS_06)<=RTTTL_BUF && sizeof(MUS_07)<=RTTTL_BUF && sizeof(MUS_08)<=RTTTL_BUF && sizeof(MUS_09)<=RTTTL_BUF && sizeof(MUS_10)<=RTTTL_BUF && sizeof(MUS_11)<=RTTTL_BUF && sizeof(MUS_12)<=RTTTL_BUF && sizeof(MUS_13)<=RTTTL_BUF && sizeof(MUS_14)<=RTTTL_BUF && sizeof(MUS_15)<=RTTTL_BUF && sizeof(MUS_16)<=RTTTL_BUF && sizeof(MUS_17)<=RTTTL_BUF && sizeof(MUS_18)<=RTTTL_BUF && sizeof(MUS_19)<=RTTTL_BUF && sizeof(MUS_20)<=RTTTL_BUF && sizeof(MUS_21)<=RTTTL_BUF && sizeof(MUS_22)<=RTTTL_BUF && sizeof(MUS_23)<=RTTTL_BUF && sizeof(MUS_24)<=RTTTL_BUF && sizeof(MUS_25)<=RTTTL_BUF,"RTTTL_BUF trop petit");
#define NB_MUSIC (ARRAY_LEN(buzMusic)-1)   // numero de la derniere melodie ( 0 = aucune )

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
  bool H12;                   // horloge 12 h ( point en haut a gauche pour PM )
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
const size_t capacityMQTT = 1792;   // decouverte Home Assistant ( textes copiés dans le document )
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
uint8_t compteurLancement=0;   // incrémenté a chaque lancement ( Home Assistant : relance depuis zero )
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
// modifications a enregistrer ( setConfig -> commitConfig ) , cumulables
#define CFG_JSON   1    // config.json
#define CFG_EEPROM 2    // materiel , redemarrage necessaire
#define CFG_REBOOT 4
#define CFG_RESET  8    // oubli du wifi
byte upCfg=0;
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
// annonce Home Assistant ( mqtt.ino ) , par ordre de priorité
#define TOPIC_HA_STATUS "homeassistant/status"   // Home Assistant y publie online / offline
enum { HA_RIEN , HA_ANNONCE , HA_NETTOYAGE , HA_SUPPRIME };
byte haAction=HA_RIEN;
unsigned long haAt=0;
bool haTemp=false;         // temperature / humidité deja annoncées
bool haHum=false;
String haAncienPrefixe;    // prefixe precedent , a nettoyer
String  networkName;
bool espreboot = false;
bool uploadWeb = false;   // /Upload : fichier de l'interface web ( pas de reboot )
bool otaReboot = false;   // fin de mise a jour OTA : redemarrage a faire


// boutons
byte clic=0;
// dernier clic de chaque bouton ( page Infos ) : nombre de clics ( negatif = appui long ) et heure
int btnLastClic[2]={0,0};
time_t btnLastAt[2]={0,0};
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
// File d'attente : messages reçus pendant l'affichage d'une zone (le texte en cours ne doit pas être modifié)
#define NOTIF_FILE 6
sNotif notifTmp;
sNotif notifFile[NOTIF_FILE];
byte notifFileZone[NOTIF_FILE];
byte notifFileNb=0;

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

#include "sprites.h"     // animations de l'afficheur

//******************************************************************
// Fonctions a valeurs par defaut , definies dans les autres fichiers
// ( les autres fonctions sont declarées automatiquement )
//******************************************************************
// config.ino
void debugEeprom(bool rEp=true);
void readEConfig(bool reset=false);
void questionMotDePasse();
String createJson(sConfigSys  &config,bool flagCreate=false,bool forWeb=false);
// sorties.ino
void audio(char action='P');
void cmdLED(bool val,int intLED=configSys.LEDINT,byte C=configSys.color);
bool sortieRelais();
bool niveauRelais(bool actif);
void fxLED(byte c=configSys.fxcolor, bool blocking=false);
// affichage.ino
void displayNotif(String Msg,uint8_t NZO=zoneMsg,byte type=0,textPosition_t pos=PA_LEFT, uint16_t S=configSys.scrollSpeed ,uint16_t P=configSys.pauseTime , byte fi=1,byte fo=1,char flag='D',byte An=0,int cycle=1,uint8_t lumNotif=configSys.intensity);
void getFormatClock(char *psz, bool f = true);
void cmdLum(bool val,byte I=configSys.intensity);
void infoSetup(int step,String txt="");
// mqtt.ino
void haDemande(byte action,unsigned long delai=0);
// reseau.ino
int sendURL(const char *Url,byte n=0);
void ToBox(const char *Url,byte numero=0);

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
 questionMotDePasse();   // terminal USB : changement du mot de passe ( 5 s au demarrage )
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
// Connexion WIFI ( matrices au minimum pendant la connexion : moins de courant pendant la calibration radio )
  P.setIntensity(0);
  wifiMan();
  platformWifiNoSleep();
  P.setIntensity(1);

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
  MQTTclient.setSocketTimeout(5);   // broker qui ne repond pas : 5 s au lieu de 15 ( affichage figé )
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
  if (otaReboot) rebootNow("NotifheureXL",__LINE__);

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
            if (configSys.HA) haDemande(HA_ANNONCE);   // ajoute l'interrupteur lum dans Home Assistant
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
       btnLastClic[0]=bouton1->clicks;
       btnLastAt[0]=now();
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
       btnLastClic[1]=bouton2->clicks;
       btnLastAt[1]=now();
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
      // zone libre : charge le message suivant de la file s'il y en a un
      if (!Notification[i].Alert) depilerNotif(i);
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
      haUpdate();
      }
    }
    // alarme ou minuteur modifiés ( bouton , web , MQTT , fin de minuteur , alarme ) : etat envoyé tout de suite
    static uint32_t sigAlarmeMin=0xFFFFFFFFUL, sigAff=0xFFFFFFFFUL;
    uint32_t sAff=(CR?1UL:0)|(configSys.DHT?2UL:0)|((uint32_t)configSys.intensity<<2);
    if (alarmeMinuteurSig()!=sigAlarmeMin || sAff!=sigAff) {
      sigAlarmeMin=alarmeMinuteurSig();
      sigAff=sAff;
      if (configSys.broker && MQTTclient.connected()) MQTTsend();
    }
    if (configSys.broker) MQTTreglages();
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

    // surveillance reseau : toutes les heures , toutes les 5 min tant que l'heure n'est pas synchronisée
    // ( coupure de courant : la box peut revenir après le Notifheure )
    // internet ou heure KO : relance SNTP et wifi ; redemarrage au 3e echec d'affilée
    static unsigned long netCheckAt = 0;
    static byte netEchecs = 0;
    if (netCheckAt==0) netCheckAt=millis();
    bool heureOK = ntpOK && (now()-_lastSynchro < 7200);   // synchro NTP de moins de 2 h
    unsigned long netDelai = heureOK ? 3600000UL : 300000UL;
    if (millis()-netCheckAt >= netDelai) {
      netCheckAt=millis();
      testnet();
      heureOK = ntpOK && (now()-_lastSynchro < 7200);
      if (netOK && heureOK) {
        netEchecs=0;
      } else {
        netEchecs++;
        bootLog("Surveillance : internet "+String(netOK?"ok":"KO")+" , heure "+String(heureOK?"ok":"KO")+" , echec "+String(netEchecs)+"/3");
        if (netEchecs>=3) rebootNow("NotifheureXL",__LINE__);
        startNTP();
        WiFi.reconnect();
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
      rebootNow("NotifheureXL",__LINE__);
    }

} // fin loop
