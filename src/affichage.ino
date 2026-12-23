// ******************************************************************
// AFFICHAGE : matrices , horloge , notifications , luminosite
// ******************************************************************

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

// Copie un texte dans un tampon de BUF_SIZE octets : 159 octets au plus, sans couper un caractere UTF-8
void copieNotif(const String &src, char *dst) {
  size_t n = src.length();
  if (n > BUF_SIZE-1) {
    n = BUF_SIZE-1;
    // le premier octet non copié ne doit pas être une suite de caractère UTF-8 ( 10xxxxxx )
    while (n > 0 && ((uint8_t)src.charAt(n) & 0xC0) == 0x80) n--;
  }
  memcpy(dst, src.c_str(), n);
  dst[n] = '\0';
}

// La zone a-t-elle un message en attente dans la file ?
bool notifFileZonePresente(byte zone) {
  for (byte k=0;k<notifFileNb;k++) if (notifFileZone[k]==zone) return true;
  return false;
}

// Met notifTmp en file d'attente pour la zone
void enfilerNotif(byte zone) {
  if (notifFileNb>=NOTIF_FILE) {
    DBG("File notifications pleine : message ignore");
    return;
  }
  notifFile[notifFileNb]=notifTmp;
  notifFileZone[notifFileNb]=zone;
  notifFileNb++;
}

// Copie le plus ancien message en attente de la zone dans la zone active
void depilerNotif(byte zone) {
  for (byte k=0;k<notifFileNb;k++) {
    if (notifFileZone[k]==zone) {
      Notification[zone]=notifFile[k];
      Notification[zone].Alert=true;
      for (byte j=k;j<notifFileNb-1;j++) {
        notifFile[j]=notifFile[j+1];
        notifFileZone[j]=notifFileZone[j+1];
      }
      notifFileNb--;
      return;
    }
  }
}

void displayNotif(String Msg,uint8_t NZO,byte type,textPosition_t pos, uint16_t S ,uint16_t P , byte fi,byte fo,char flag,byte An,int cycle,uint8_t lumNotif) {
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
 // zone occupee (texte en cours, zone pas encore chargee, ou message deja en file) : on passe par la file
 bool occupee = Notification[NZO].Alert || !::P.getZoneStatus(NZO) || notifFileZonePresente(NZO);
 notifTmp = Notification[NZO];
 sNotif &cible = occupee ? notifTmp : Notification[NZO];
 //transfert message
 copieNotif(Msg, cible.Notif);
 utf8Ascii(cible.Notif);
  cible.Alert=true;
  cible.type=type;
  cible.pos=pos;
  cible.speed=S;
  cible.pause=P;
  cible.fxIn=fi;
  cible.fxOut=fo;
 // cible.intensity=LuN;
    cible.intensity=lumNotif;
  cible.cycle=cycle;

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
     cible.fxIn=1;
     cible.fxOut=1;
     break;
    case 1: // type info
    DBG("mode info");
    //cible.speed=40;
    if (P<1000) cible.pause=1000;
    cible.pos=PA_CENTER;
    cible.fxIn=24;
    cible.fxOut=4;
    break;
    case 2: // type fix
    DBG("mode fix");
    //cible.speed=40;
    cible.pause=0;
    cible.pos=PA_CENTER;
    cible.fxIn=0;
    cible.fxOut=13;
    break;
    case 3: // animation Pac
    DBG("Animation pac man");
    cible.speed=round((24/ZWP[NZO])*5+15);
    //cible.pause=0;
    cible.pos=PA_LEFT;
    cible.fxIn=14;
    cible.fxOut=14;
    cible.AnIn=0;
    cible.AnOut=13;
    break;
    case 4: // animation Pac
    DBG("Animation fleche");
    //P.setSpriteData(heart, W_HEART, F_HEART,heart, W_HEART, F_HEART);
    //cible.speed=40;
    //cible.pause=0;
    cible.pos=PA_LEFT;
    cible.fxIn=14;
    cible.fxOut=14;
    cible.AnIn=1;
    cible.AnOut=14;
    break;
    case 5: // animation Pac
    DBG("Animation roll");

    //cible.speed=60;
    //cible.pause=0;
    cible.pos=PA_LEFT;
    cible.fxIn=14;
    cible.fxOut=14;
    cible.AnIn=2;
    cible.AnOut=15;
    break;
    case 6: // fx perso
    DBG("fx perso");
    if (cible.fxIn==10) cible.speed=10;
    if (cible.fxIn==11) cible.speed=60;
    if (P<1000) cible.pause=1000;  // minimum 1s pour voir les effets
    //cible.pos=PA_CENTER;
    break;
    case 7: // fx perso
    DBG("animation perso");
    cible.pos=PA_LEFT;
    cible.fxIn=14;
    cible.fxOut=14;
    cible.AnIn=An;
    cible.AnOut=An;
    break;
    case 9 : // type infoSys
    DBG("mode infoSys");
    cible.speed=30;
    cible.pause=1000;
    cible.pos=PA_CENTER;
    cible.fxIn=24;
    cible.fxOut=4;
    break;
    case 10 : // affichage DHT
    DBG("mode Print dHT");
    cible.speed=20;
    cible.pause=3000;
    cible.pos=PA_CENTER;
    cible.fxIn=24;
    cible.fxOut=15;
    break;
  }

  if (occupee) enfilerNotif(NZO);
}  // fin displaynotif

//lecture historique
void displayHisto() {
//LuN=configSys.intensity;
String msgHisto;
char djh[10];
static int iH=0;
static uint32_t timerhist=0;
if( millis() - timerhist >= 60000) {
              iH = 0;
               timerhist = millis();
              }
time_t t = histNotif[iH].date;
if (configSys.H12) sprintf(djh,"%d:%02d %s",hourFormat12(t),minute(t),isPM(t)?"PM":"AM");
else sprintf(djh,"%02d:%02d",hour(t),minute(t));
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

// caracteres de l'horloge 12 h ( definis dans Font_smallclock.h et Big_Segment_Clock.h )
#define CH_PM       71   // point PM seul
#define CH_PAUSE_PM 72   // petit pause + point PM
#define CH_PLAY_PM  73   // petit play + point PM
// 74 ( \x4A ) : vide de la largeur d'un chiffre : heures 1 a 9 , evite le decalage au passage a 10

void getFormatClock(char *psz, bool f)
// Code pour affichage time
{

  if (configSys.HOR) {
  if (zoneTime==zoneMsg) displayClock();
  char Sec[4] = "";
  // zone de 4 matrices : pas la place pour les secondes avec le symbole du minuteur ou de l'alarme.
  // masquées a l'affichage seulement , le reglage SEC n'est pas modifié
  bool secondes=configSys.SEC && !(hardConfig.zoneTime<5 && (configSys.REV || minuteur>0));

  if (CR) displayTimer(psz,f);
  else {
    if (secondes) { sprintf(Sec,"%02d",second());
                        createSecondes(Sec);
                        }
  //sprintf(psz, "%02d%c%02d%s", timeClient.getHours(), (f ? ':' : ' '), timeClient.getMinutes(),Sec);
    // 1er caractere : vide ou symbole du minuteur , variante avec le point PM en haut a gauche ( polices : 71 , 72 , 73 )
    // 12 h : heure sans zero ( 1 a 12 ) , le point PM ne prend pas de place en plus
    bool pm=configSys.H12 && isPM();
    char c0=(minuteur>0 ? (CRStop ? (pm ? CH_PAUSE_PM : 92) : (pm ? CH_PLAY_PM : 93)) : (pm ? CH_PM : ' '));
    if (configSys.H12) sprintf(psz, "%c%s%d%c%02d%s%c",c0,(hourFormat12()<10 ? "\x4A" : ""),hourFormat12(), (f ? ':' : ' '), minute(),Sec,(configSys.REV?'.':' '));
    else sprintf(psz, "%c%02d%c%02d%s%c",c0,hour(), (f ? ':' : ' '), minute(),Sec,(configSys.REV?'.':' '));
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

void cmdLum(bool val,byte I) {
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
            optionsNum(&notifAudio.fx,val,0,NB_MUSIC);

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

// type de matrice choisi dans l'interface ( EEPROM ) , avant chaque P.begin
// broches selon le cablage enregistré ( ESP8266 ) , fixes sur ESP32
uint8_t pinCS() {
#if defined(ESP8266)
  return hardConfig.cablage ? CS_PIN_V0 : CS_PIN_STD;
#else
  return CS_PIN;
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

void infoSetup(int step,String txt) {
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
