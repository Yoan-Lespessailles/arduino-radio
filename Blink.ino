/*******************************************************************
  Web radio simple à base d'ESP32 et VS1053
  Basé sur un sketch de Vince Gellár (github.com/vincegellar)
  Bibliotheque VS1053 de baldram (https://github.com/baldram/ESP_VS1053_Library)
  Plus d'infos:  https://electroniqueamateur.blogspot.com/2021/03/esp32-et-vs1053-ecouter-la-radio-sur.html
*********************************************************************/

#include <VS1053.h>
#include <WiFiManager.h>
#include <ESP32_VS1053_Stream.h>
#include <PubSubClient.h>

// broches utilisées
// MISO:D19 MOSI:D18 SCK:D5 
#define VS1053_CS     32
#define VS1053_DCS    33
#define VS1053_DREQ   15
//#define BUILTIN_LED   13

#define SPI_CLK_PIN 5
#define SPI_MISO_PIN 19
#define SPI_MOSI_PIN 18


#define BUFFSIZE 64 //32, 64 ou 128
uint8_t mp3buff[BUFFSIZE];

int volume = 85;  // volume sonore 0 à 100

#define NOMBRECHAINES 3 // nombre de chaînes prédéfinies
int chaine = 0; //station actuellement sélectionnée

uint8_t abf = 0;
uint8_t ahf = 0;
const char* lien;
const char* mqtt_server = "test.mosquitto.org";

// creation tableau [amplifhautefrequence,lowerhautefrequence,amplifbassefa,lowerbassefrequence]
uint8_t tonalite[4] = {ahf,1,abf,15};

uint8_t space=0;

VS1053 player(VS1053_CS, VS1053_DCS, VS1053_DREQ);
WiFiManager wm;
ESP32_VS1053_Stream stream;
WiFiClient espClient; 
PubSubClient client(espClient);
unsigned long lastMsg = 0;
#define MSG_BUFFER_SIZE	(50)
char msg[MSG_BUFFER_SIZE];
int value = 0;

// connexion à une chaine
void connexionChaine() {

  stream.stopSong();  
  delay(100);

  switch (chaine) {
    case 0:
      lien = "http://stream03.ustream.ca/cism128.mp3";
      break;

    case 1:
      lien = "http://icecast.omroep.nl/radio6-bb-mp3";
      break;

    case 2:
      lien = "http://n08a-eu.rcs.revma.com/xh00fwuptg0uv";
      break;
  }

  Serial.print("Connexion à : ");
  Serial.println(lien);

  stream.connecttohost(lien);

  delay(500);
  if (!stream.isRunning()) {
  Serial.println("Stream not running !");
}
  audio_showstation(lien);
}

void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  for (int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();

  // Switch on the LED if an 1 was received as first character
  if ((char)payload[0] == '1') {
    digitalWrite(BUILTIN_LED, LOW);
  } else {
    digitalWrite(BUILTIN_LED, HIGH);
  }
  if ((char)payload[0] == 'n') {
    Serial.println("Chaine suivante");
      if (chaine < (NOMBRECHAINES - 1)) {
        chaine++;
      }
      else { // retour au début de la liste
        chaine = 0;
      }
      Serial.println(chaine);
      client.publish("RadioMoi/Treble", msg);
      player.setTone(tonalite);
      connexionChaine();
  }
  if ((char)payload[0] == 'v') {
    Serial.println("Chaine précédente");
      if (chaine < (NOMBRECHAINES - 1)) {
        chaine--;
      }
      else { // retour au début de la liste
        chaine = 0;
      }
      Serial.println(chaine);
      connexionChaine();
  }
  if ((char)payload[0] == 'y') {
    if (volume < 100) {
        Serial.println("Plus fort");
        volume++;
        player.setVolume(volume);
        snprintf (msg, MSG_BUFFER_SIZE, " %d ", volume);
        client.publish("RadioMoi/Volume", msg);
      }
  }
  if ((char)payload[0] == 'b') {
    if (volume > 0) {
        Serial.println("Moins fort");
        volume--;
        player.setVolume(volume);
        snprintf (msg, MSG_BUFFER_SIZE, " %d ", volume);
        client.publish("RadioMoi/Volume", msg);
      }
  }
  if ((char)payload[0] == 'g') {
    if(tonalite[2] < 15){
        tonalite[2]++;
        Serial.println("basses plus fortes : ");
        player.setTone(tonalite);
        snprintf (msg, MSG_BUFFER_SIZE, " %d ", tonalite[2]);
        client.publish("RadioMoi/Bass", msg);
      }
      Serial.println(tonalite[2]);
  }

  if ((char)payload[0] == 'f') {
    if(tonalite[2] > 0){
        tonalite[2]--;
        Serial.println("basses plus faibles : ");
        player.setTone(tonalite);
        snprintf (msg, MSG_BUFFER_SIZE, " %d ", tonalite[2]);
        client.publish("RadioMoi/Bass", msg);
      }
      Serial.println(tonalite[2]);
  }
  if ((char)payload[0] == 'j') {
    if(tonalite[0] < 15){
        tonalite[0]++;
        Serial.println("aigus plus importants : ");
        player.setTone(tonalite);
        snprintf (msg, MSG_BUFFER_SIZE, " %d ", tonalite[0]);
        client.publish("RadioMoi/Treble", msg);
      }
      Serial.println(tonalite[0]);
  }
  if ((char)payload[0] == 'h') {
    if(tonalite[0] > 0){
        tonalite[0]--;
        Serial.println("aigus moins importants : ");
        player.setTone(tonalite);
        snprintf (msg, MSG_BUFFER_SIZE, " %d ", tonalite[0]);
        client.publish("RadioMoi/Treble", msg);
      }
      Serial.println(tonalite[0]);
  }
  if ((char)payload[0] == 'd') {
    tonalite[0] = 0;
    tonalite[2] = 0;
    Serial.println("tonalité par défaut");
    snprintf (msg, MSG_BUFFER_SIZE, "0");
    client.publish("RadioMoi/Bass", msg);
    snprintf (msg, MSG_BUFFER_SIZE, "0");
    client.publish("RadioMoi/Treble", msg);
    player.setTone(tonalite);
  }
  if ((char)payload[0] == 's') {
    space ++;
      if (space > 3) {
        space=0;
      }
    snprintf (msg, MSG_BUFFER_SIZE, " %d ", space);
    client.publish("RadioMoi/Spatial", msg);
    }
}

void reconnect() {
  // Loop until we're reconnected
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    // Create a random client ID
    String clientId = "ESP8266Client-";
    clientId += String(random(0xffff), HEX);
    // Attempt to connect
    if (client.connect(clientId.c_str())) {
      Serial.println("connected");
      client.subscribe("RadioMoi/Commande");
      client.subscribe("RadioMoi/Volume");
      client.subscribe("RadioMoi/Balance");
      client.subscribe("RadioMoi/Bass");
      client.subscribe("RadioMoi/Treble");
      client.subscribe("RadioMoi/StationActuelle");
      client.subscribe("RadioMoi/StationInfos");
      client.subscribe("RadioMoi/StationCodec");
      client.subscribe("RadioMoi/StationDebit");
      client.subscribe("RadioMoi/Spatial");
      client.subscribe("RadioMoi/ConfigChaine");
      client.subscribe("RadioMoi/NumChaine");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 1 seconds");
      // Wait 5 seconds before retrying
      delay(1000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BUILTIN_LED,OUTPUT);

  
  bool res;
  res = wm.autoConnect("AutoConnectAP","password"); // password protected ap

  if(!res) {
    Serial.println("Failed to connect");
    // ESP.restart();
  } 

  else {
    //if you get here you have connected to the WiFi    
    Serial.println("connected...yeey :)");
  }

  SPI.setHwCs(true);
  SPI.begin(SPI_CLK_PIN, SPI_MISO_PIN, SPI_MOSI_PIN);

  if (!stream.startDecoder(VS1053_CS, VS1053_DCS, VS1053_DREQ) || !stream.isChipConnected()) {
    Serial.println("Decoder not running - system halted");
  }
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
  connexionChaine();
  

  Serial.println("\n\nRadio WiFi");
  Serial.println("");

  Serial.println("Controles: ");
  Serial.println("\t n+ , v-: synthoniser une autre chaine");
  Serial.println("\t y+ / b-: controle du volume");
  Serial.println("\t g+ / f-: controle des basses");
  Serial.println("\t j+ / h-: controle des aigus");
  Serial.println("\t d : tonalite par default");
  Serial.println("\t s : spatialisation");

  Serial.print("Connexion au reseau ");

  SPI.begin();

  player.begin();
  player.switchToMp3Mode();
  player.setVolume(volume);
  player.setTone(tonalite); //aigus et basses

  player.setSpacialization(space);

  
  audio_showstation(lien);
}

void loop() {

  if (!client.connected()) {
    reconnect();
  }
  client.loop();
  stream.loop();
  
  if (Serial.available()) {
    char c = Serial.read();
    

    // n: prochaine chaine
    if (c == 'n') {
      Serial.println("Chaine suivante");
      if (chaine < (NOMBRECHAINES - 1)) {
        chaine++;
      }
      else { // retour au début de la liste
        chaine = 0;
      }
      Serial.println(chaine);
      connexionChaine();
    }

    // v: chaine précédente
    if (c == 'v') {
      Serial.println("Chaine précédente");
      if (chaine < (NOMBRECHAINES - 1)) {
        chaine--;
      }
      else { // retour au début de la liste
        chaine = 0;
      }
      Serial.println(chaine);
      connexionChaine();
    }

    // y: augmenter le volume
    if (c == 'y') {
      if (volume < 100) {
        Serial.println("Plus fort");
        volume++;
        player.setVolume(volume);
      }
    }

    // b: diminuer le volume
    if (c == 'b') {
      if (volume > 0) {
        Serial.println("Moins fort");
        volume--;
        player.setVolume(volume);
      }
    }

    // g: augmenter les basses
    if (c == 'g') {
      if(tonalite[2] < 15){
        tonalite[2]++;
        Serial.println("basses plus fortes : ");
        player.setTone(tonalite);
      }
      Serial.println(tonalite[2]);
    }
    // f: diminuer les basses
    if (c == 'f') {
      if(tonalite[2] > 0){
        tonalite[2]--;
        Serial.println("basses plus faibles : ");
        player.setTone(tonalite);
      }
      Serial.println(tonalite[2]);
    }
    // j: augmenter les aigus
    if (c == 'j') {
      if(tonalite[0] < 15){
        tonalite[0]++;
        Serial.println("aigus plus importants : ");
        player.setTone(tonalite);
      }
      Serial.println(tonalite[0]);
    }
    // h: diminuer les aigus
    if (c == 'h') {
      if(tonalite[0] > 0){
        tonalite[0]--;
        Serial.println("aigus moins importants : ");
        player.setTone(tonalite);
      }
      Serial.println(tonalite[0]);
    }

    //d: tonalité par défaut
    if(c=='d'){
      tonalite[0] = 0;
      tonalite[2] = 0;
      Serial.println("tonalité par défaut");
      player.setTone(tonalite);
    }

    //s = spatialisation
    if(c=='s'){
      space ++;
      if (space > 3) {
        space=0;
      }
      player.setSpacialization(space);
      Serial.println(space);
    }
}
}

void audio_showstation(const char* info) {
    Serial.printf("Station: %s\n", info);
}