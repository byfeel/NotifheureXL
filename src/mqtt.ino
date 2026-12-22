// ******************************************************************
// MQTT et Home Assistant
// ******************************************************************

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

// date de demarrage ( UTC ) , 0 tant que l'heure n'est pas synchronisée
time_t bootTime() {
  static time_t boot=0;
  time_t utc=time(nullptr);
  if (boot==0 && utc>1600000000) boot=utc-millis()/1000;
  return boot;
}

// alarme et minuteur : jours de l'alarme ( 1 = dimanche , comme weekday() de TimeLib )
String jourAlarme() {
  static const char* noms[]={"","Di","Lu","Ma","Me","Je","Ve","Sa"};
  String s;
  for (int i=1;i<8;i++) if (configSys.alDay[i]) { if (s.length()) s+=" "; s+=noms[i]; }
  return s.length()?s:String("aucun");
}
// etat du minuteur : inactif , en cours , en pause
const char* minuteurEtat() {
  if (minuteur<=0) return "inactif";
  return CRStop ? "en pause" : "en cours";
}
// signature de l'alarme et du minuteur : tout changement envoie l'etat tout de suite
uint32_t alarmeMinuteurSig() {
  uint32_t s=(minuteur>0?1:0)|(CRStop?2:0)|(configSys.REV?4:0);
  s|=(uint32_t)configSys.timeREV[0]<<3;     // heure : 5 bits
  s|=(uint32_t)configSys.timeREV[1]<<9;     // minute : 6 bits
  s|=(uint32_t)configSys.CrTime<<22;         // duree par defaut : 7 bits
  s|=(uint32_t)(compteurLancement&7)<<29;    // relance : meme durée , nouvelle heure de fin
  for (int i=1;i<8;i++) if (configSys.alDay[i]) s|=1UL<<(14+i);
  return s;
}

// reglages du materiel et du minuteur , sujet retenu /reglages : aucun mot de passe , aucune URL
// publié au changement et apres chaque connexion au broker
void MQTTreglages() {
  static uint32_t dernier=0;
  if (!MQTTclient.connected()) { dernier=0; return; }   // apres une reconnexion , tout est republié
  uint32_t sig=(uint32_t)hardConfig.zoneTime | ((uint32_t)hardConfig.XL<<8) | ((uint32_t)hardConfig.typeLED<<9)
             | ((uint32_t)hardConfig.typeAudio<<12) | ((uint32_t)hardConfig.maxDisplay<<16) | ((uint32_t)configSys.CrTime<<24);
  if (sig==dernier) return;
  dernier=sig;
  DynamicJsonDocument doc(256);
  doc["zoneTime"]=hardConfig.zoneTime;
  doc["XL"]=hardConfig.XL;
  doc["typeLED"]=hardConfig.typeLED;
  doc["typeAudio"]=hardConfig.typeAudio;
  doc["maxDisplay"]=hardConfig.maxDisplay;
  doc["crtime"]=configSys.CrTime;
  char buffer[256];
  if (doc.overflowed() || measureJson(doc)>=sizeof(buffer)) return;
  serializeJson(doc,buffer);
  MQTTclient.publish((topicName+TOPIC_REGLAGES).c_str(),buffer,true);
}

// publication de l'etat ( message retenu : Home Assistant le retrouve apres un redemarrage )
void MQTTsend() {
  GetTemp();   // update info temp
  char buffer[768];
  DynamicJsonDocument docMqtt(1024);
  if (_dht) {
    docMqtt["temperature"] = serialized(String(temperature,2));
    if (_hum) docMqtt["humidity"] = serialized(String(humidity,2));
  }
  docMqtt["rssi"] = WiFi.RSSI();
  time_t boot=bootTime();
  if (boot>0) {
    char iso[26];
    strftime(iso,sizeof(iso),"%Y-%m-%dT%H:%M:%S+00:00",gmtime(&boot));
    docMqtt["up"] = uptostring(time(nullptr)-boot);
    docMqtt["boot"] = String(iso);
  }
  docMqtt["ip"] = WiFi.localIP().toString();
  docMqtt["sec"] = configSys.SEC;
  docMqtt["h12"] = configSys.H12;
  // alarme et minuteur
  char hAlarme[6];
  snprintf(hAlarme,sizeof(hAlarme),"%02d:%02d",configSys.timeREV[0],configSys.timeREV[1]);
  docMqtt["alarme"] = configSys.REV;
  docMqtt["alarmeHeure"] = hAlarme;
  docMqtt["alarmeJours"] = jourAlarme();
  docMqtt["minuteurEtat"] = minuteurEtat();
  docMqtt["dureeMinuteur"] = configSys.CrTime;
  // affichage : minuteur sur la matrice , température , intensité
  docMqtt["cr"] = CR;
  docMqtt["ddht"] = configSys.DHT;
  docMqtt["int"] = configSys.intensity;
  // reste du minuteur : seulement en pause ( pendant le décompte , minuteurFin suffit )
  if (minuteur>0 && CRStop) docMqtt["minuteurReste"] = minuteur;
  // fin du minuteur : heure UTC , seulement quand il tourne ( Home Assistant : capteur horodatage )
  time_t utc=time(nullptr);
  if (minuteur>0 && !CRStop && utc>1600000000) {
    char iso[26];
    time_t fin=utc+minuteur;
    strftime(iso,sizeof(iso),"%Y-%m-%dT%H:%M:%S+00:00",gmtime(&fin));
    docMqtt["minuteurFin"] = String(iso);
  }
  docMqtt["hor"] = configSys.HOR;
  docMqtt["lum"] = configSys.LUM;
  // Si led
  if (hardConfig.typeLED >0 ) {
    docMqtt["led"] =configSys.LED;
    docMqtt["ledState"] =configSys.LED ? "on" : "off";
    if (hardConfig.typeLED == 1 || hardConfig.typeLED == 3) {
      docMqtt["ledint"] =configSys.LEDINT;
      docMqtt["brightnessLed"] =map(configSys.LEDINT,0,100,0,255);   // home assistant : brillance sur 8 bits
    }
  }
  DBG("envoie publication MQTT");
  // message trop grand pour le tampon : rien n'est envoyé plutôt qu'un message tronqué
  size_t taille=measureJson(docMqtt);
  if (docMqtt.overflowed() || taille>=sizeof(buffer)) {
    Serial.println(String(F("MQTT : etat trop grand ( "))+String(taille)+F(" octets )"));
    return;
  }
  serializeJson(docMqtt, buffer);
  MQTTclient.publish((topicName+TOPIC_STATE).c_str(), buffer, true);
  // capteur detecté apres la derniere annonce : a ajouter dans Home Assistant
  if (configSys.HA && haAction==HA_RIEN && ((_dht && !haTemp) || (_hum && !haHum))) haDemande(HA_ANNONCE);
}

void MQTTcallback(char* topic, byte* payload, unsigned int length) {
String t;
t=topic;
// Home Assistant vient de (re)demarrer : nouvelle annonce , avec un delai aleatoire pour menager le broker
if (t==TOPIC_HA_STATUS) {
  if (configSys.HA && length==6 && memcmp(payload,"online",6)==0) haDemande(HA_ANNONCE,random(1000,6000));
  return;
}
DynamicJsonDocument docMqtt(1024);   // message entrant ( textes non copiés : ne rien publier avant d'avoir tout lu )
DeserializationError err=deserializeJson(docMqtt, payload, length);
if (err) {
  DBG("Message MQTT ignoré , JSON invalide : "+String(err.c_str()));
  return;
}
String KeyValue,key,val;
if (configSys.DEBUG)   Serial.println("Message MQTT ["+t+"] ");
// notification
if (t==topicName+TOPIC_NOTIF) {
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
else if (t==topicName+TOPIC_OPTIONS) {
 JsonObject root = docMqtt.as<JsonObject>();
  for (JsonPair kv : root) {
      key=kv.key().c_str();
      key.toUpperCase();
      val=kv.value().as<String>();
      if (key=="LEDINT" ) {
            int valnumber;
            valnumber = atoi(val.c_str());
            if (valnumber>0) valnumber = max(1,(int)map(valnumber,0,255,0,100));   // la plus faible brillance n'eteint pas la led
            val=String(valnumber);
      }
      SetOptions(key,val);
            if (configSys.DEBUG) Serial.println("options : clé="+key+" - val="+String(val));
  }
      if (upOpt>0) updateOptions();
     
}
// le sujet /config n'est plus écouté : les réglages passent uniquement par /Config ( POST ) ou le câble USB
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

// ******************************************************************
// Home Assistant : creation automatique des entités ( MQTT discovery )
// https://www.home-assistant.io/integrations/mqtt/#mqtt-discovery
//   <prefixe>/<type>/<id notifheure>/<objet>/config
//   - message retenu avec la configuration : l'entité est créée ou mise a jour
//   - message retenu vide : l'entité est supprimée
// Ne pas changer les uniq_id : Home Assistant perdrait les reglages des utilisateurs
// ******************************************************************

// demande une annonce , faite par haUpdate dans loop ( jamais pendant la reception d'un message )
void haDemande(byte action,unsigned long delai) {
  if (action>haAction) haAction=action;   // la demande la plus complete l'emporte
  haAt=millis()+delai;
}

String haTopic(const String &prefixe,const char* type,const char* objet) {
  return prefixe+"/"+type+"/"+idNotif+"/"+objet+"/config";
}

// supprime une entité
void haEfface(const String &prefixe,const char* type,const char* objet) {
  MQTTclient.publish(haTopic(prefixe,type,objet).c_str(),"",true);
}

// crée ou met a jour une entité
void haPublie(JsonDocument &doc,const char* type,const char* objet) {
  char buffer[900];
  size_t n=measureJson(doc);
  bool ok=false;
  if (!doc.overflowed() && n<sizeof(buffer)) {
    serializeJson(doc,buffer);
    ok=MQTTclient.publish(haTopic(configSys.prefixdiscovery,type,objet).c_str(),buffer,true);
  }
  if (!ok) Serial.println(String(F("Home Assistant : annonce impossible "))+type+"/"+objet+" ( "+String(n)+" octets )");
  yield();
}

// partie commune : appareil et origine
void haAppareil(JsonDocument &doc) {
  doc.clear();
  JsonObject device = doc.createNestedObject("dev");
  device["ids"]=idNotif;
  device["name"]="NotifHeure_"+String(hardConfig.nom);
  device["mf"]="byfeel";
  device["mdl"]=_HARDWARE;
  device["hw"]=espType;
  device["sn"]=idNotif;
  device["sw"]=_VERSION;
  device["cu"]="http://"+WiFi.localIP().toString();
  JsonObject origine = doc.createNestedObject("o");
  origine["name"]=_HARDWARE;
  origine["sw"]=_VERSION;
  origine["url"]=F("https://github.com/byfeel/NotifheureXL");
}

// partie commune aux entités. nom : ajouté par Home Assistant apres celui de l'appareil ,
// nullptr = nom du device_class , traduit dans la langue de l'utilisateur
void haEntite(JsonDocument &doc,const char* uniq,const __FlashStringHelper* nom,const __FlashStringHelper* tpl) {
  haAppareil(doc);
  doc["~"]=topicName;
  doc["avty_t"]="~" TOPIC_AVAIL;   // en ligne / hors ligne
  doc["stat_t"]="~" TOPIC_STATE;
  doc["uniq_id"]=String(uniq)+"_"+idNotif;
  if (nom) doc["name"]=nom;
  if (tpl) doc["val_tpl"]=tpl;
}

// mesure numerique ( avec historique et statistiques )
void haMesure(JsonDocument &doc,const char* objet,const char* uniq,const __FlashStringHelper* classe,const __FlashStringHelper* unite,const __FlashStringHelper* tpl,int decimales,bool diag) {
  haEntite(doc,uniq,nullptr,tpl);
  doc["dev_cla"]=classe;
  doc["unit_of_meas"]=unite;
  doc["stat_cla"]="measurement";
  doc["sug_dsp_prc"]=decimales;
  if (diag) doc["ent_cat"]="diagnostic";
  haPublie(doc,"sensor",objet);
}

// interrupteur : objet = clé dans l'etat et dans les options
void haInter(JsonDocument &doc,const char* objet,const __FlashStringHelper* nom,const __FlashStringHelper* icone) {
  String k=objet;
  haEntite(doc,objet,nom,nullptr);
  doc["val_tpl"]="{{ 'ON' if value_json."+k+F(" else 'OFF' }}");
  doc["cmd_t"]="~" TOPIC_OPTIONS;
  doc["pl_on"]="{\""+k+"\":true}";
  doc["pl_off"]="{\""+k+"\":false}";
  doc["stat_on"]="ON";
  doc["stat_off"]="OFF";
  doc["ic"]=icone;
  haPublie(doc,"switch",objet);
}

// bouton : 3 declencheurs d'automatisation ( simple , double , triple clic ) , supprimés si le bouton est absent
void haBouton(JsonDocument &doc,int btn,bool present) {
  const char* types[]={"button_short_press","button_double_press","button_triple_press"};
  for (int c=1;c<=3;c++) {
    String objet="btn"+String(btn)+"-"+String(c);
    if (!present) { haEfface(configSys.prefixdiscovery,"device_automation",objet.c_str()); continue; }
    haAppareil(doc);
    doc["atype"]="trigger";
    doc["t"]=topicName+"/btn"+String(btn);
    doc["type"]=types[c-1];
    doc["stype"]="button_"+String(btn);
    doc["pl"]=String(c);
    haPublie(doc,"device_automation",objet.c_str());
  }
}

// nom d'entité sans accents , en minuscules , lettres et chiffres seulement ( « Séjour » -> sejour )
String slugNom(String s) {
  static const char* const accents[]={"é","è","ê","ë","É","È","Ê","Ë","à","â","ä","À","Â","Ä","ô","ö","Ô","Ö",
                                      "î","ï","Î","Ï","ç","Ç","ù","û","ü","Ù","Û","Ü","ÿ","ñ","Ñ"};
  static const char sans[]="eeeeEEEEaaaAAAooOOiiIIcCuuuUUUynN";
  for (unsigned i=0;i<sizeof(accents)/sizeof(accents[0]);i++) s.replace(accents[i], String(sans[i]));
  String r="";
  for (unsigned i=0;i<s.length();i++) {
    char c=s[i];
    if (c>='A' && c<='Z') c+=32;
    if ((c>='a' && c<='z') || (c>='0' && c<='9')) r+=c;
    else if (r.length() && r[r.length()-1]!='_') r+='_';
  }
  while (r.length() && r[r.length()-1]=='_') r.remove(r.length()-1);
  return r.length() ? r : String("notifheure");
}

// notifications : entité notify.notifheure_<nom> , utilisable par notify.send_message.
// Accepte un texte simple , ou le JSON complet ( msg et opt ) préparé par un script
void haMessage(JsonDocument &doc) {
  String nom=slugNom(hardConfig.nom);
  haEntite(doc,"message",F("Message"),nullptr);
  doc.remove("stat_t");   // une entité notify n'a pas d'etat
  doc["uniq_id"]="notifheure_"+idNotif+"_message";   // le meme que dans utility/script HA/notifheure.yaml
  doc["def_ent_id"]="notify.notifheure_"+nom;   // nom sans accents ( slugNom )
  doc["cmd_t"]="~" TOPIC_NOTIF;
  doc["cmd_tpl"]=F("{{ value if value.strip().startswith('{') else {'msg':value} | to_json }}");
  doc["ic"]=F("mdi:message-text-clock");
  haPublie(doc,"notify","message");
}

// supprime toutes les entités du Notifheure
void haEffaceTout(const String &prefixe) {
  const char* sensors[]={"temperature","humidity","wifi","up","ip","alarme_heure","alarme_jours","minuteur_etat","minuteur_fin"};
  const char* switchs[]={"sec","h12","hor","lum","alarme"};
  for (const char* o : sensors) haEfface(prefixe,"sensor",o);
  for (const char* o : switchs) haEfface(prefixe,"switch",o);
  haEfface(prefixe,"light","led");
  haEfface(prefixe,"notify","message");
  for (int b=1;b<=2;b++) for (int c=1;c<=3;c++) haEfface(prefixe,"device_automation",("btn"+String(b)+"-"+String(c)).c_str());
  haEfface(prefixe,"number","duree_minuteur");
  haEfface(prefixe,"button","lancer_minuteur");
  haEfface(prefixe,"button","pause_minuteur");
  haEfface(prefixe,"button","arret_minuteur");
  haTemp=haHum=false;
}

// annonce les entités presentes et supprime celles des options retirées.
// Capteur de temperature et photocellule : un defaut de detection peut etre passager , leurs entités
// ne sont supprimées que si l'option n'est pas compilée ou sur demande ( nettoyage , bouton de l'interface web )
void MQTTconfig(bool nettoyage) {
  DynamicJsonDocument doc(capacityMQTT);
  const String prefixe=configSys.prefixdiscovery;
  // capteur de temperature
  if (_dht) {
    haMesure(doc,"temperature","temp",F("temperature"),F("°C"),F("{{ value_json.temperature | default(none) }}"),1,false);
    haTemp=true;
  } else if (nettoyage || !OPT_HOME) { haEfface(prefixe,"sensor","temperature"); haTemp=false; }
  if (_hum) {
    haMesure(doc,"humidity","hum",F("humidity"),F("%"),F("{{ value_json.humidity | default(none) }}"),0,false);
    haHum=true;
  } else if (nettoyage || !OPT_HOME) { haEfface(prefixe,"sensor","humidity"); haHum=false; }
  // diagnostic
  haMesure(doc,"wifi","rssi",F("signal_strength"),F("dBm"),F("{{ value_json.rssi }}"),0,true);
  haEntite(doc,"up",F("Dernier démarrage"),F("{{ value_json.boot | default(none) }}"));
  doc["dev_cla"]=F("timestamp");
  doc["ent_cat"]=F("diagnostic");
  haPublie(doc,"sensor","up");
  haEntite(doc,"ip",F("Adresse IP"),F("{{ value_json.ip }}"));
  doc["ic"]=F("mdi:ip-network");
  doc["ent_cat"]=F("diagnostic");
  haPublie(doc,"sensor","ip");
  // interrupteurs
  haInter(doc,"sec",F("Secondes"),F("mdi:timer-outline"));
  haInter(doc,"h12",F("Horloge 12 h"),F("mdi:hours-24"));
  haInter(doc,"hor",F("Horloge"),F("mdi:clock-digital"));
  // alarme et minuteur : l'interrupteur commande REV ( option de l'alarme )
  haEntite(doc,"alarme",F("Alarme"),F("{{ 'ON' if value_json.alarme else 'OFF' }}"));
  doc["cmd_t"]="~" TOPIC_OPTIONS;
  doc["pl_on"]=F("{\"REV\":true}");
  doc["pl_off"]=F("{\"REV\":false}");
  doc["stat_on"]="ON";
  doc["stat_off"]="OFF";
  doc["ic"]=F("mdi:alarm");
  haPublie(doc,"switch","alarme");
  haEntite(doc,"alarme_heure",F("Heure de l'alarme"),F("{{ value_json.alarmeHeure | default(none) }}"));
  doc["ic"]=F("mdi:alarm");
  haPublie(doc,"sensor","alarme_heure");
  haEntite(doc,"alarme_jours",F("Jours de l'alarme"),F("{{ value_json.alarmeJours | default(none) }}"));
  doc["ic"]=F("mdi:calendar-week");
  haPublie(doc,"sensor","alarme_jours");
  haEntite(doc,"minuteur_etat",F("Minuteur"),F("{{ value_json.minuteurEtat | default(none) }}"));
  doc["ic"]=F("mdi:timer-outline");
  haPublie(doc,"sensor","minuteur_etat");
  // duree par defaut ( curseur ) et bouton de lancement
  haEntite(doc,"duree_minuteur",F("Durée du minuteur"),F("{{ value_json.dureeMinuteur | default(none) }}"));
  doc["cmd_t"]="~" TOPIC_OPTIONS;
  doc["cmd_tpl"]=F("{\"CRTIME\":{{ value }}}");
  doc["min"]=1;
  doc["max"]=120;
  doc["step"]=1;
  doc["unit_of_meas"]=F("min");
  doc["mode"]=F("slider");
  doc["ic"]=F("mdi:timer-cog");
  haPublie(doc,"number","duree_minuteur");
  haEntite(doc,"lancer_minuteur",F("Lancer le minuteur"),nullptr);
  doc["cmd_t"]="~" TOPIC_OPTIONS;
  doc["pl_prs"]=F("{\"LANCE\":true}");
  doc["ic"]=F("mdi:timer-play");
  haPublie(doc,"button","lancer_minuteur");
  // pause / reprise et arret du minuteur
  haEntite(doc,"pause_minuteur",F("Pause / reprendre le minuteur"),nullptr);
  doc["cmd_t"]="~" TOPIC_OPTIONS;
  doc["pl_prs"]=F("{\"PAUSE\":true}");
  doc["ic"]=F("mdi:timer-pause");
  haPublie(doc,"button","pause_minuteur");
  haEntite(doc,"arret_minuteur",F("Arrêter le minuteur"),nullptr);
  doc["cmd_t"]="~" TOPIC_OPTIONS;
  doc["pl_prs"]=F("{\"ARRET\":true}");
  doc["ic"]=F("mdi:timer-off");
  haPublie(doc,"button","arret_minuteur");
  haEntite(doc,"minuteur_fin",F("Fin du minuteur"),F("{{ value_json.minuteurFin if value_json.minuteurFin is defined else none }}"));
  doc["dev_cla"]=F("timestamp");
  haPublie(doc,"sensor","minuteur_fin");
  if (_photocell) haInter(doc,"lum",F("Luminosité automatique"),F("mdi:brightness-auto"));
  else if (nettoyage || !OPT_PHOTOCELL) haEfface(prefixe,"switch","lum");
  // notifications
  haMessage(doc);
  // sortie visuelle
  if (hardConfig.typeLED>0) {
    haEntite(doc,"led",F("LED"),nullptr);
    doc["schema"]="template";
    doc["cmd_t"]="~" TOPIC_OPTIONS;
    doc["stat_tpl"]=F("{{ value_json.ledState }}");
    doc["cmd_off_tpl"]=F("{\"led\":false}");
    if (hardConfig.typeLED == 1 || hardConfig.typeLED == 3) {
      doc["cmd_on_tpl"]=F("{\"led\":true{% if brightness is defined %},\"ledint\":{{ brightness }}{% endif %}}");
      doc["bri_tpl"]=F("{{ value_json.brightnessLed }}");
    } else doc["cmd_on_tpl"]=F("{\"led\":true}");
    haPublie(doc,"light","led");
  } else haEfface(prefixe,"light","led");
  haBouton(doc,1,hardConfig.btn1);
  haBouton(doc,2,hardConfig.btn2);
}

// traite la demande en cours ( a appeler dans loop , broker connecté )
void haUpdate() {
  if (haAction==HA_RIEN || (long)(millis()-haAt)<0) return;
  byte action=haAction;
  haAction=HA_RIEN;
  if (haAncienPrefixe.length()) { haEffaceTout(haAncienPrefixe); haAncienPrefixe=""; }   // prefixe modifié
  if (action==HA_SUPPRIME) haEffaceTout(configSys.prefixdiscovery);
  else if (configSys.HA) {
    MQTTconfig(action==HA_NETTOYAGE);
    MQTTsend();   // etat a jour pour les entités annoncées
  }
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
      // annonce a chaque connexion ( broker redemarré sans ses messages retenus ) , puis etat
        if (configSys.HA) {
          MQTTsouscription(TOPIC_HA_STATUS);
          haDemande(HA_ANNONCE);
        } else MQTTsend();

    } else {  // si erreur connexion
        statebroker=false;
        if (configSys.DEBUG) {
            DBGN("ECHEC, rc=");
            DBGN(MQTTclient.state());
          }
    }
  return MQTTclient.connected();
}
