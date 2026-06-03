#include <WiFi.h>
#include <PubSubClient.h>

// Pines del sensor ultrasónico
#define TRIGGER_PIN 26
#define ECHO_PIN 35

// IMPORTANTE:
// GPIO 34 NO sirve para LED porque es solo entrada.
// Usa GPIO 2 para el LED integrado o un LED externo.
#define LED_PIN 2

const char* ssid = "ITS";
const char* password = "suda2025";

const char* mqtt_server = "test.mosquitto.org";
const int mqtt_port = 1883;

WiFiClient espClient;
PubSubClient client(espClient);

// Mismos tópicos del backend Node.js
const char* topic_sensor = "ingenieria/embebido/telemetria";
const char* topic_actuador = "ingenieria/embebido/actuador";

void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(TRIGGER_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  digitalWrite(LED_PIN, LOW);

  setup_wifi();

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void setup_wifi() {
  delay(10);

  Serial.println();
  Serial.print("Conectando a WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi conectado");
  Serial.print("IP del ESP32: ");
  Serial.println(WiFi.localIP());
}

void callback(char* topic, byte* payload, unsigned int length) {
  String mensaje = "";

  for (int i = 0; i < length; i++) {
    mensaje += (char)payload[i];
  }

  mensaje.trim();
  mensaje.toUpperCase();

  Serial.print("Mensaje recibido en tópico [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(mensaje);

  if (String(topic) == topic_actuador) {
    if (mensaje == "ON") {
      digitalWrite(LED_PIN, HIGH);
      Serial.println("LED ENCENDIDO por comando MQTT");
    } 
    else if (mensaje == "OFF") {
      digitalWrite(LED_PIN, LOW);
      Serial.println("LED APAGADO por comando MQTT");
    } 
    else {
      Serial.println("Comando no reconocido. Usa ON u OFF.");
    }
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Intentando conectar al broker MQTT... ");

    String clientId = "ESP32Client-";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("Conectado");

      client.subscribe(topic_actuador);
      Serial.print("Suscrito al tópico: ");
      Serial.println(topic_actuador);
    } 
    else {
      Serial.print("Error, rc=");
      Serial.print(client.state());
      Serial.println(" | Reintentando en 5 segundos...");
      delay(5000);
    }
  }
}

long leerDistancia() {
  digitalWrite(TRIGGER_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIGGER_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIGGER_PIN, LOW);

  long duracion = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duracion == 0) {
    return -1;
  }

  long distanciaCm = duracion * 0.034 / 2;
  return distanciaCm;
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }

  client.loop();

  static unsigned long lastMsg = 0;

  if (millis() - lastMsg > 1000) {
    lastMsg = millis();

    long distancia = leerDistancia();

    char payload[80];
    snprintf(payload, sizeof(payload), "{\"distancia\":%ld}", distancia);

    client.publish(topic_sensor, payload);

    Serial.print("Publicado en telemetría: ");
    Serial.println(payload);
  }
}