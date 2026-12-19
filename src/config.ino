// ******************************************************************
// CONFIG : EEPROM , config.json , historique , reglages
// ******************************************************************

 //void setType() {MD_MAX72XX::setModuleType(HARDWARE_TYPE);}
/*************************
* * *lecture eeprom * * *
*************************/
void debugEeprom(bool rEp) {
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

void readEConfig(bool reset) {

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
String createJson(sConfigSys  &config,bool flagCreate,bool forWeb) {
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
        if (key=="prefixha") if (validString(value,1,20) && value!=configSys.prefixdiscovery)
          {  val=value;
            if (configSys.HA) {      // entités a supprimer sous l'ancien prefixe
              if (haAncienPrefixe.length()==0) haAncienPrefixe=configSys.prefixdiscovery;
              haDemande(HA_ANNONCE);
            }
            val.toCharArray(configSys.prefixdiscovery,sizeof(configSys.prefixdiscovery));
            upCfg=1;
          }
        if (key=="ofh") { configSys.offsetH=value.toFloat();upCfg=1; }
        if (key=="oft") { configSys.offsetT=value.toFloat();upCfg=1; }
        if (key=="ha") if (optionsBool(&configSys.HA,value)) { upCfg=1; haAction=HA_RIEN; haDemande(configSys.HA ? HA_ANNONCE : HA_SUPPRIME); }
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
        if (key=="mqttconfig") {
          if (!configSys.HA) rep="Home Assistant non activé";
          else if (!MQTTclient.connected()) rep="MQTT non connecté";
          else { haDemande(HA_NETTOYAGE); rep="MQTT -> OK"; }
        }

        if (key=="wifireset" && value=="true") {rep="Reset WIFI - reboot";upCfg=9;}
        if (key=="allreset" && value=="true") {rep="Reset usine - reboot -";readEConfig(true);upCfg=9;}
        if (key=="reboot" && value=="true") {rep="reboot en cours";upCfg=8;}
        if (key=="setupreset" && value=="true") {readEConfig(true);rep="Reset configuration setup";upCfg=8;}
        if (key=="purge" && value=="true") {LittleFS.remove(fileHist);histoDirty=false;rep=loadHisto(fileHist,histNotif);}

  if (memupcfg)  upCfg=10;
        return rep;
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
