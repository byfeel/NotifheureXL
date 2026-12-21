// ******************************************************************
// RESEAU : wifi , OTA , mDNS , requetes box , heure NTP , journal de demarrage
// ******************************************************************

int sendURL(const char *Url,byte n) {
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

void ToBox(const char *Url,byte numero) {
  int httpCode;
  if (configSys.box)  {
    httpCode=sendURL(Url,numero);
    infoBOX=String(numero)+":"+String(httpCode);   // statut en memoire ( renvoyé par /getInfo )
  }
}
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

// Fonction serveur
// ************** OTA
static bool otaFS=false;        // envoi du systeme de fichiers en cours
static unsigned int otaPct=0;   // progression ( % ) pour le journal en cas d'erreur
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
        otaPct=0;
        otaFS = ArduinoOTA.getCommand() != U_FLASH;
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
    otaPct = total ? progress / (total / 100) : 0;

    if (hardConfig.zoneTime <5) sprintf(Notification[1].Notif,"Up %u%%", (progress / (total / 100)));
    else sprintf(Notification[1].Notif,"Upload  %u%%", (progress / (total / 100)));
    P.print(Notification[1].Notif);
  });
  ArduinoOTA.onError([](ota_error_t error) {
      if (error==OTA_AUTH_ERROR) return;   // mauvais mot de passe : rien n'a commencé , ne pas redemarrer
      // journal : 1 debut , 2 connexion , 3 reception ( donnees en retard ) , 4 fin ( fichier incomplet ou abimé )
      // ( pas pendant l'envoi du systeme de fichiers : LittleFS est demonté )
      if (!otaFS) bootLog("OTA erreur "+String((int)error)+" a "+String(otaPct)+"%");
      P.print("ER ...");
      delay(500);
      rebootNow("reseau",__LINE__);
    // OTAerreur=true;
   //if (config.DEBUG) Serial.printf("Error[%u]: ", error);
  });
  ArduinoOTA.setRebootOnSuccess(false);   // redemarrage fait par platformRestart
#if defined(ESP32)
  // attente des donnees : 1 s par defaut , trop court ( un paquet wifi perdu suffit a faire echouer l'envoi
  // vers 60-70 % ) - 10 s comme espota.py cote ordinateur ( reglage absent sur ESP8266 )
  ArduinoOTA.setTimeout(10000);
#endif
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
// redemarrage avec trace dans le journal ( fichier et ligne a l'origine )
void rebootNow(const char* fichier,int line) {
  // sauvegardes differées encore en attente ( option modifiée moins de 5 s avant ) : enregistrées avant de redemarrer
  // sauf apres l'envoi d'un systeme de fichiers par OTA ( il ne faut pas y reecrire l'ancienne config )
  if (!otaFS) {
    if (configDirty) { configDirty=false; saveConfigSys(fileconfig,createJson(configSys,true)); }
    if (histoDirty) { histoDirty=false; saveHisto(fileHist,createHisto(histNotif)); }
  }
  bootLog("REBOOT demande "+String(fichier)+".ino ligne "+String(line)+" heap="+String(ESP.getFreeHeap()));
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
platformWifiPower();
// wifi deja enregistré : pas de portail tout de suite
//  1 - 2 essais de 20 s
//  2 - la box refuse ( codes recus , certaines box refusent quelques minutes apres un redemarrage ) : 4 essais de plus
//      aucune reponse ( radio sourde apres un redemarrage logiciel , certains ESP8266 ) : seul un redemarrage aide
//  3 - toujours rien : redemarrage immediat , le portail AP ne s'ouvre qu'apres WIFI_FAILS_PORTAIL demarrages ratés d'affilée
#define WIFI_FAILS_PORTAIL 10
bool hasSaved = wifiManager.getWiFiIsSaved();
uint32_t wifiFails = platformWifiFailsGet();
bool connected;
if (hasSaved) {
  wifiManager.setEnableConfigPortal(false);
  wifiManager.setConnectRetries(2);
  P.print("WiFi ...");
  connected = wifiManager.autoConnect("AP-NotifXL");
  if (!connected && platformWifiReasonsCount()>0) {
    wifiManager.setConnectRetries(4);
    connected = wifiManager.autoConnect("AP-NotifXL");
  }
  if (!connected) {
    wifiFails++;
    bootLog("WIFI echec apres "+String((millis()-wifiT0)/1000)+"s status="+String(WiFi.status())+" refus box: "+platformWifiReasons()+" demarrage rate "+String(wifiFails)+"/" + String(WIFI_FAILS_PORTAIL));
    if (wifiFails<WIFI_FAILS_PORTAIL) {
      platformWifiFailsSet(wifiFails);
      P.print("Reboot");
      delay(200);
      rebootNow("reseau",__LINE__);
    }
    // demarrages ratés en serie : portail en dernier recours
    platformWifiFailsSet(0);
    wifiManager.setEnableConfigPortal(true);
    wifiManager.setConnectRetries(3);
    connected = wifiManager.startConfigPortal("AP-NotifXL");
  }
} else connected = wifiManager.autoConnect("AP-NotifXL");
if (connected) platformWifiFailsSet(0);
bootLog(String("WIFI ")+(connected?"connecte":"ECHEC")+" en "+String((millis()-wifiT0)/1000)+"s status="+String(WiFi.status())+" rssi="+String(WiFi.RSSI())+" refus box: "+platformWifiReasons()+(wifiSaved?" ( identifiants saisis au portail )":""));
if (wifiSaved) {
      // nouveaux identifiants enregistrés depuis le portail
      P.print(connected ? "Wifi OK" : "Reboot");
      delay(1500);
      rebootNow("reseau",__LINE__);
  }
if (!connected) {
          // pas de connexion et portail expiré : nouvel essai apres redemarrage
          P.print("erreur AP");
            delay(200);
            rebootNow("reseau",__LINE__);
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

// test acces internet : GET simple , sans les donnees de la box ( ne pas passer par sendURL )
// adresse prevue pour ce test : repond 204 sans contenu ( un portail captif repond autre chose )
void testnet() {
  http.begin(htclient,"http://connectivitycheck.gstatic.com/generate_204");
  http.setTimeout(2000);
  netcode=http.GET();
  http.end();
  netOK=(netcode==204);
}
