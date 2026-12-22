// ******************************************************************
// WEB : pages , /Config , /Options , /Notification , /Upload , mot de passe
// ******************************************************************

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
  // reinitialisations et redemarrage : formulaire POST uniquement ( jamais par un lien ou une image ) ,
  // reinitialisations : mot de passe défini et confirmation ( confirme=<nom de l'action> )
  static const char* const reservees[]={"wifireset","allreset","setupreset"};
  for (int i=0;i<server.args();i++) {
    String k=server.argName(i);
    k.toLowerCase();
    if (server.arg(i)!="true") continue;
    bool reinit=false;
    for (const char* r : reservees) if (k==r) reinit=true;
    if (!reinit && k!="reboot") continue;
    if (server.method()!=HTTP_POST) { server.send(405,"text/plain","Action reservee au formulaire ( POST )"); return; }
    if (reinit) {
      if (hardConfig.adminPass[0]==0) { server.send(403,"text/plain","Definissez d'abord un mot de passe"); return; }
      if (server.arg("confirme")!=k) { server.send(400,"text/plain","Confirmation requise : confirme="+k); return; }
    }
  }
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
              if (key=="plain" || key=="confirme") continue;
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
if (configSys.broker && MQTTclient.connected()) MQTTsend();   // Home Assistant : valeurs modifiees depuis la page web
     server.sendHeader("Access-Control-Allow-Origin", "*");
     server.send(200, "text/plain",rep);
     if (rst || reboot) {
       delay(1000);   // laisse partir la reponse
       if (rst) wifiReset();
       rebootNow("web",__LINE__);
     }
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
