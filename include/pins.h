// ******************************************************************
// NotifheureXL - Materiel installé et brochage
// ******************************************************************
// Seules les matrices sont obligatoires : le programme fonctionne
// avec toutes les options a 0.
//
// Pour chaque theme :
//   OPT_xxx 1 = option installée ( le type se choisit ensuite dans
//               l'interface web , page Setup , comme avant )
//   OPT_xxx 0 = option absente : code desactivé , broches non utilisées ,
//               quel que soit le reglage de l'interface web
//
// Le brochage est choisi automatiquement selon la carte compilée
// ( environnement platformio d1_mini = ESP8266 , esp32dev = ESP32 ).
// Cartes compatibles : docs/MISE_A_JOUR.md , section "Cartes compatibles et branchements"
//   ESP8266 : 4 Mo de flash ( D1 mini , NodeMCU ... )
//   ESP32   : ESP32 classique uniquement ( WROOM-32 ) , pas de C3 / S2 / S3 / C6
//             module WROVER : GPIO 16 et 17 pris par la PSRAM ( pas de son : buzzer et DFPlayer )
// Une erreur de compilation signale deux options sur la meme broche.
// ******************************************************************
#pragma once

// ==================================================================
// MATRICES ( obligatoire ) - bus SPI materiel
// ==================================================================
// Type de module MAX7219 PAR DEFAUT ( nouvelle installation ou mise a jour depuis 1.1.x ) :
// il se change ensuite dans l'interface web ( Réglages , onglet Matériel ) , sans recompiler.
// Si l'affichage est inversé , en miroir ,
// les caracteres a l'envers ou dans le desordre , essayer les autres types
//   MD_MAX72XX::FC16_HW       modules 4 en 1 generiques , puce CMS ( le plus courant )
//   MD_MAX72XX::ICSTATION_HW  kits ICStation
//   MD_MAX72XX::GENERIC_HW    modules generiques avec puce DIP ( traversante )
//   MD_MAX72XX::PAROLA_HW     modules Parola
// Si tout l'afficheur est a l'envers ( texte de droite a gauche , tete en bas ) ,
// c'est en general le sens de montage : DIN doit etre du coté droit vu de face.
#ifndef HARDWARE_TYPE
  #define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#endif
// Cablage ESP8266 ( reglable ensuite dans l'interface web , Réglages puis onglet Matériel , sans recompiler ) :
//   CABLAGE_V0 0 = cablage actuel ( Notifheure version 1 et suivantes ) : CS sur 15 ( D8 )
//   CABLAGE_V0 1 = ancien Notifheure , avant la version 1 : CS sur 12 ( D6 )
//                  ( et fil RX du DFPlayer sur 15 ( D8 ) au lieu de 12 )
// CABLAGE_V0 n'est que la valeur PAR DEFAUT ( nouvelle installation ou mise a jour depuis 1.x / 2.0.0 ) :
// si l'afficheur reste eteint ou bloqué sur "Reboot ..." apres une mise a jour , la mise a jour est bien faite :
// choisir "ancien Notifheure" dans la page Réglages ( onglet Matériel ) de l'interface web.
#ifndef CABLAGE_V0
  #define CABLAGE_V0 0
#endif
#if defined(ESP8266)
  #define CLK_PIN   14  // SCK  ( D5 sur D1 mini )
  #define DATA_PIN  13  // MOSI ( D7 sur D1 mini )
  #define CS_PIN_STD 15 // CS   ( D8 sur D1 mini ) - cablage actuel
  #define CS_PIN_V0  12 // CS   ( D6 sur D1 mini ) - ancien Notifheure avant la version 1
  #if CABLAGE_V0
    #define CS_PIN  CS_PIN_V0
  #else
    #define CS_PIN  CS_PIN_STD
  #endif
#elif defined(ESP32)
  #define CLK_PIN   18  // SCK  ( VSPI )
  #define DATA_PIN  23  // MOSI ( VSPI )
  #define CS_PIN    5   // CS   ( VSPI )
#endif

// ==================================================================
// SORTIE : notification visuelle ( LED , relais ou ring/strip neopixel )
// type choisi dans l'interface web
// ==================================================================
#ifndef OPT_SORTIE
  #define OPT_SORTIE 1
#endif
#if defined(ESP8266)
  #define LEDPIN 5      // D1 sur D1 mini
#elif defined(ESP32)
  #define LEDPIN 25
#endif
// neopixel
#define LED_COUNT  16         // nombre de leds du ring ou strip
#define NEOTYPELED NEO_GRB
//   NEO_GRB   : la plupart des neopixel
//   NEO_GRBW  : neopixel avec led blanche ( RGB + Blanc )
//   NEO_RGB   : plus rare ( v1 FLORA )

// ==================================================================
// AUDIO : buzzer / HP ou lecteur MP3 DFPlayer
// type choisi dans l'interface web
// ==================================================================
#ifndef OPT_AUDIO
  #define OPT_AUDIO 1
#endif
// AUDIOPINTX : sortie buzzer , ou fil TX du DFPlayer
// AUDIOPINRX : fil RX du DFPlayer ( DFPlayer uniquement )
#if defined(ESP8266)
  #define AUDIOPINTX 4    // D2 sur D1 mini
  #define AUDIOPINRX_STD 12 // D6 sur D1 mini - cablage actuel
  #define AUDIOPINRX_V0  15 // D8 sur D1 mini - ancien Notifheure avant la version 1 ( echange avec CS )
  #if CABLAGE_V0
    #define AUDIOPINRX AUDIOPINRX_V0
  #else
    #define AUDIOPINRX AUDIOPINRX_STD
  #endif
#elif defined(ESP32)
  #define AUDIOPINTX 16   // UART2 RX
  #define AUDIOPINRX 17   // UART2 TX
#endif

// ==================================================================
// HOME : capteur de temperature
// ==================================================================
#ifndef OPT_HOME
  #define OPT_HOME 1
#endif
// type de capteur
#define SENSOR_DHT     1   // DHT11 / DHT22 ( detection auto du modele ) - temp + humidité
#define SENSOR_DS18B20 2   // sonde 1-Wire - temperature seule ( resistance 4,7k vers 3,3V )
#ifndef HOME_SENSOR
  #define HOME_SENSOR SENSOR_DHT
#endif
// broche DHT ou DS18B20
#if defined(ESP8266)
  #define HOME_PIN 16     // D0 sur D1 mini
#elif defined(ESP32)
  #define HOME_PIN 4
#endif

// ==================================================================
// PHOTOCELLULE : reglage automatique de l'intensité des matrices
// presence detectée au demarrage
// ==================================================================
#ifndef OPT_PHOTOCELL
  #define OPT_PHOTOCELL 1
#endif
#if defined(ESP8266)
  #define PINAUTO_LUM A0
#elif defined(ESP32)
  #define PINAUTO_LUM 33  // ADC1 obligatoire ( l'ADC2 ne fonctionne pas avec le wifi )
                          // et resistances internes ( 32 ou 33 ) pour la detection de presence
#endif
// montage : photoresistance entre 3.3V et la broche , resistance fixe <= 22k entre la broche et GND
// detection ( ESP32 ) : test d'impedance pull-up / pull-down au demarrage , aucun composant en plus
// detection ( ESP8266 ) : A0 du D1 mini est tiré a GND par son pont diviseur -> ~0 si absent

// ==================================================================
// BOUTONS : actions manuelles ( simple , double , triple clic )
// boutons actifs choisis dans l'interface web
// ==================================================================
#ifndef OPT_BOUTONS
  #define OPT_BOUTONS 1
#endif
// bouton entre la broche et GND ( pull-up interne )
#if defined(ESP8266)
  #define PIN_BTN1 2      // D4 sur D1 mini
  #define PIN_BTN2 0      // D3 sur D1 mini
#elif defined(ESP32)
  #define PIN_BTN1 32
  #define PIN_BTN2 27     // 33 reservé a la photocellule
#endif


// ******************************************************************
// Verification des conflits de broches ( ne pas modifier )
// ******************************************************************
// broches reellement utilisées ( -1 si option absente )
#if OPT_SORTIE
  #define _P_LED LEDPIN
#else
  #define _P_LED -1
#endif
#if OPT_AUDIO
  #define _P_ATX AUDIOPINTX
  #define _P_ARX AUDIOPINRX
#else
  #define _P_ATX -1
  #define _P_ARX -1
#endif
#if OPT_HOME
  #define _P_HOME HOME_PIN
#else
  #define _P_HOME -1
#endif
#if OPT_BOUTONS
  #define _P_B1 PIN_BTN1
  #define _P_B2 PIN_BTN2
#else
  #define _P_B1 -1
  #define _P_B2 -1
#endif

#define _PC(a,b)  ((a) >= 0 && (a) == (b))
#define _PCMAT(p) (_PC(p,CLK_PIN) || _PC(p,DATA_PIN) || _PC(p,CS_PIN))

#if _PCMAT(_P_LED)
  #error "SORTIE : LEDPIN utilise une broche des matrices"
#endif
#if _PCMAT(_P_ATX) || _PCMAT(_P_ARX)
  #error "AUDIO : broche commune avec les matrices"
#endif
#if _PC(_P_ATX,_P_LED) || _PC(_P_ARX,_P_LED)
  #error "AUDIO : broche commune avec SORTIE"
#endif
#if _PCMAT(_P_HOME)
  #error "HOME : broche commune avec les matrices"
#endif
#if _PC(_P_HOME,_P_LED) || _PC(_P_HOME,_P_ATX) || _PC(_P_HOME,_P_ARX)
  #error "HOME : broche commune avec SORTIE ou AUDIO"
#endif
#if _PCMAT(_P_B1) || _PCMAT(_P_B2)
  #error "BOUTONS : broche commune avec les matrices"
#endif
#if _PC(_P_B1,_P_LED) || _PC(_P_B2,_P_LED) || _PC(_P_B1,_P_ATX) || _PC(_P_B2,_P_ATX) || _PC(_P_B1,_P_ARX) || _PC(_P_B2,_P_ARX)
  #error "BOUTONS : broche commune avec SORTIE ou AUDIO"
#endif
#if _PC(_P_B1,_P_HOME) || _PC(_P_B2,_P_HOME)
  #error "BOUTONS : broche commune avec HOME"
#endif
#if _PC(_P_B1,_P_B2)
  #error "BOUTONS : les deux boutons sur la meme broche"
#endif
// photocellule ( ESP32 seulement : A0 de l'ESP8266 est une entree dediée )
#if defined(ESP32) && OPT_PHOTOCELL
  #if _PCMAT(PINAUTO_LUM) || _PC(PINAUTO_LUM,_P_LED) || _PC(PINAUTO_LUM,_P_ATX) || _PC(PINAUTO_LUM,_P_ARX) || _PC(PINAUTO_LUM,_P_HOME) || _PC(PINAUTO_LUM,_P_B1) || _PC(PINAUTO_LUM,_P_B2)
    #error "PHOTOCELLULE : broche deja utilisée"
  #endif
#endif
