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
          rebootNow("mqtt",__LINE__);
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
