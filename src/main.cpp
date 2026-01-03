#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "secrets.h"
#include <ArduinoJson.h>
#include <NTPClient.h>
#include <WiFiUdp.h>

/*CONFIGURACION HORA*/
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", -21600, 60000);

#define LED_BOMBA 23

const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;
const char* mqtt_server = MQTT_SERVER;
const int mqtt_port = MQTT_PORT;


const char *topic_config = TOPIC_CONFIG;
const char* topic_bomba_orden = TOPIC_BOMBA;
const char* topic_estado = TOPIC_ESTADO;

WiFiClient espClient;
PubSubClient client(espClient);

bool dias[7] = {false};
int inicio = -1;
int fin = -1;
bool status = false;
bool riego = false;

void bomba(bool encender){
  if(encender != status){
    status = encender;
    if(encender){
      digitalWrite(LED_BOMBA,HIGH);
      client.publish(TOPIC_ESTADO, "Bomba Encendida", true);
    }else{
      digitalWrite(LED_BOMBA,LOW);
      client.publish(TOPIC_ESTADO, "Bomba Apagada", true);
    }
  }
}

void horario_riego(){
  if(inicio == -1 || fin == -1){
    return;
  }

  int dia = timeClient.getDay();
  int hora = timeClient.getHours();
  int minutos = timeClient.getMinutes();

  int minutos_actuales = (hora*60) + minutos;

  bool dia_correcto = dias[dia];
  bool hora_correcta = (minutos_actuales >= inicio && minutos_actuales < fin);
  bool regar = dia_correcto && hora_correcta;

  if(regar){
    if(!status){
      bomba(true);
    }
    riego = true;
  }else{
    if(riego){
      bomba(false);
      riego = false;
    }
  }
}

void callback(char*topic, byte* payload, unsigned int length){
  String mensaje = "";

  for(unsigned int i = 0; i<length; i++){
    mensaje += (char) payload[i];
  }
  mensaje.trim();

  String topicStr = String(topic);
  if(topicStr == TOPIC_BOMBA){
    if(mensaje == "ON"){
      bomba(true);
    }else if(mensaje == "OFF"){
      bomba(false);
    }
  }else if(topicStr == TOPIC_CONFIG){
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, mensaje);

    if(!error){
      //nueva config
      for(int i=0; i<7; i++){
        dias[i] = false;
      }

      JsonArray dias_recibidos = doc["dias"];
      for(int d: dias_recibidos){
        if(d >= 0 && d <= 6){
          dias[d] = true;
        }
      }

      const char* iniStr = doc["inicio"];
      const char* finStr = doc["fin"];

      int h, m;
      sscanf(iniStr, "%d:%d", &h,&m);
      inicio = (h*60)+m;
      sscanf(finStr, "%d:%d", &h,&m);
      fin = (h*60)+m;

      horario_riego();

    }else{
      Serial.println("Json error");
    }
  }
}

void setup_wifi(){
  delay(10);
  Serial.println();
  Serial.print("Conectando a WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi conectado!");
  
  timeClient.begin();

}

void reconnect(){
  while (!client.connected()) {
    Serial.print("Intentando conexión MQTT...");
    String clientId = "ESP32Client-";
    clientId += String(random(0xffff), HEX);
    
    if (client.connect(clientId.c_str())) {
      Serial.println("Conectado al Broker...");
      client.subscribe(topic_config);
      client.subscribe(topic_bomba_orden);
      client.subscribe(topic_estado);
    } else {
      Serial.print("Fallo, rc=");
      Serial.print(client.state());
      Serial.println(" intentando de nuevo en 5 segundos");
      delay(5000);
    }
  }
}

void setup(){
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
  pinMode(LED_BOMBA, OUTPUT);
  digitalWrite(LED_BOMBA, LOW);
}

void loop(){
  if (!client.connected()) {
    reconnect();
  }
  client.loop();
  timeClient.update();
  horario_riego();
}