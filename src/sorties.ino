// ******************************************************************
// SORTIES et capteur : LED , NeoPixel , son , boutons , alarme , temperature
// ******************************************************************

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

// fonction audio ( 0:none , 1 : Buzzer , 2 = MP3player )
void audio(char action)
{
switch (hardConfig.typeAudio) {
  case 1 : // Buzzer - HP
          if (notifAudio.fx>0)
          {
          //  String song= "AdamsFami:d=4,o=6,b=127:8c,f,8a,f,8c,b5,2g,8f,e,8g,e,8e5,a5,2f,8c,f,8a,f,8c,b5,2g,8f,e,8c,d,8e,1f,8c,8d,8e,8f,1p,8d,8e,8f_,8g,1p,8d,8e,8f_,8g,p,8d,8e,8f_,8g,p,c,8e,1f";
                notifAudio.state=true;

                // melodie copiée de la flash vers la RAM : la bibliotheque la lit pendant toute la lecture
                static char rtttlBuf[RTTTL_BUF];
                strncpy_P(rtttlBuf, buzMusic[constrain(notifAudio.fx,0,(int)NB_MUSIC)], sizeof(rtttlBuf)-1);
                rtttlBuf[sizeof(rtttlBuf)-1]=0;
                rtttl::begin(AUDIOPINTX, rtttlBuf);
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

// sortie visuelle de type relais ( 2 : actif a l'etat haut , 4 : actif a l'etat bas )
bool sortieRelais() { return hardConfig.typeLED==2 || hardConfig.typeLED==4; }
// niveau de la broche pour activer ( true ) ou couper ( false ) le relais
bool niveauRelais(bool actif) { return hardConfig.typeLED==4 ? !actif : actif; }

void cmdLED(bool val,int intLED,byte C) {
  uint32_t color=couleur[C];
  if (intLED<=0 && !sortieRelais() ) val=false;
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
    case 2 : // relais actif a l'etat haut
    case 4 : // relais actif a l'etat bas
    {
      digitalWrite(LEDPIN,niveauRelais(val));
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
void fxLED(byte c, bool blocking) {
  DBG(" FXLED : valeur fx="+String(notifLed.fx)+" typeLED ="+String(hardConfig.typeLED)+" couleur ="+String(c));
  if (hardConfig.typeLED==1) notifLed.fx = constrain(notifLed.fx, 1, 3);   // led simple : allumé , flash , fondu
  else if (sortieRelais()) {notifLed.fx=1;notifLed.speed=100;}    // relais : allumé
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
uint8_t pinAudioRx() {
#if defined(ESP8266)
  return hardConfig.cablage ? AUDIOPINRX_V0 : AUDIOPINRX_STD;
#else
  return AUDIOPINRX;
#endif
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
    case 2 : // relais actif a l'etat haut
    case 4 : // relais actif a l'etat bas
    {
    // niveau ecrit avant de passer en sortie : pas de declenchement bref du relais au demarrage
    digitalWrite(LEDPIN,niveauRelais(configSys.LED));
    pinMode(LEDPIN,OUTPUT);
    digitalWrite(LEDPIN,niveauRelais(configSys.LED));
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
// minuteur et alarme : 1 a 3 = Url Action 1 a 3 ( interface web ) , 8 a 10 acceptés aussi
if (btn==10) actionClick=(btnclic>=1 && btnclic<=3) ? btnclic+7 : btnclic;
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
