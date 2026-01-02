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


const char *topic_test = TOPIC_TEST;
const char* topic_bomba_orden = TOPIC_BOMBA;
const char* topic_estado = TOPIC_ESTADO;

WiFiClient espClient;
PubSubClient client(espClient);

void callback(char* topic, byte* payload, unsigned int length){
  String mensaje = "";
  int dia = timeClient.getDay();

  String semana[7] = {"Domingo", "Lunes", "Martes", "Miercoles", "Jueves", "Viernes", "Sabado"};
  
  for(unsigned int i = 0; i<length; i++){
    mensaje += (char)payload[i];
  }

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, mensaje);

  if(error){
    Serial.println("JSON no válido");
    Serial.println(error.c_str());
    return;
  }

  const char* mensaje_r = doc["mensaje"];
  const char* valor = doc["valor"];

  Serial.println(mensaje_r);
  Serial.println(valor);

  //mostrar la hora después de recibir el mensaje de confirmación
  timeClient.update();
  Serial.println(timeClient.getFormattedTime());
  Serial.print("Hoy es: ");
  Serial.println(semana[dia]);
}

/*
void callback(char* topic, byte* payload, unsigned int length){
  Serial.print("Mensaje recibido en [");
  Serial.print(topic);
  Serial.print("]: ");

  String mensaje = "";
  for (unsigned int i = 0; i < length; i++) {
    mensaje += (char)payload[i];
  }
  Serial.println(mensaje);
  mensaje.trim();
  if (String(topic) == topic_bomba_orden) {
    if (mensaje == "ON") {
      Serial.println(">>> ENCENDIENDO BOMBA (LED) <<<");
      digitalWrite(LED_BOMBA, HIGH); 
      client.publish(topic_estado, "Bomba Encendida"); 
    } 
    else if (mensaje == "OFF") {
      Serial.println(">>> APAGANDO BOMBA (LED) <<<");
      digitalWrite(LED_BOMBA, LOW); 
      client.publish(topic_estado, "Bomba Apagada"); 
    }
  }
}*/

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
      client.subscribe(topic_test);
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
  /*
  pinMode(LED_BOMBA, OUTPUT);
  digitalWrite(LED_BOMBA, LOW);
  */

}

void loop(){
  if (!client.connected()) {
    reconnect();
  }
  client.loop();
  timeClient.update();
  /*
  static unsigned long lastMsg = 0;
  unsigned long now = millis();
  if (now - lastMsg > 5000) {
    lastMsg = now;
    Serial.println("Publicando mensaje: Hola desde ESP32");
    client.publish(topic_test, "prueba realizada con éxito");
  }*/
}