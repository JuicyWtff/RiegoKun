#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "secrets.h"

#define LED_BOMBA 2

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
      digitalWrite(LED_BOMBA, HIGH); // Prende el LED
      client.publish(topic_estado, "Bomba Encendida"); // Avisa al mundo
    } 
    else if (mensaje == "OFF") {
      Serial.println(">>> APAGANDO BOMBA (LED) <<<");
      digitalWrite(LED_BOMBA, LOW); // Apaga el LED
      client.publish(topic_estado, "Bomba Apagada"); // Avisa al mundo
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
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void reconnect(){
  while (!client.connected()) {
    Serial.print("Intentando conexión MQTT...");
    String clientId = "ESP32Client-";
    clientId += String(random(0xffff), HEX);
    
    if (client.connect(clientId.c_str())) {
      Serial.println("¡Conectado al Broker!");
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
  pinMode(LED_BOMBA, OUTPUT);
  digitalWrite(LED_BOMBA, LOW);
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);

}

void loop(){
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  static unsigned long lastMsg = 0;
  unsigned long now = millis();
  if (now - lastMsg > 5000) {
    lastMsg = now;
    Serial.println("Publicando mensaje: Hola desde ESP32");
    client.publish(topic_test, "prueba realizada con éxito");
  }
}