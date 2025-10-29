#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include "RandomForest.h" 

const char* ssid = "Cremini by selrasa";
const char* password = "creminiyuk";
const char* mqtt_server = "192.168.1.38"; 
const int mqtt_port = 1883; 

#define DHTPIN 4
#define DHTTYPE DHT22

String labels[] = {
  "Dingin",         // Label 0
  "Sejuk Nyaman",   // Label 1
  "Nyaman Optimal", // Label 2
  "Hangat Nyaman",  // Label 3
  "Panas"           // Label 4
};

Eloquent::ML::Port::RandomForest model;

const char* dht_topic = "esp32/dht22/data"; 

WiFiClient espClient;
PubSubClient client(espClient);

DHT dht(DHTPIN, DHTTYPE);

long lastMsg = 0;
char msg[150]; 

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Menghubungkan ke ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi terhubung");
  Serial.print("IP address ESP32: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Mencoba koneksi MQTT...");
    String clientId = "ESP32Client-";
    clientId += String(random(0xffff), HEX);
    
    if (client.connect(clientId.c_str())) {
      Serial.println("terhubung!");
    } else {
      Serial.print("gagal, rc=");
      Serial.print(client.state());
      Serial.println(" coba lagi dalam 5 detik");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  dht.begin();
  Serial.println("ESP32 dengan Classifier Model siap.");
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop(); 

  long now = millis();
  if (now - lastMsg > 5000) {
    lastMsg = now;

    float h = dht.readHumidity();
    float t = dht.readTemperature(); 

    if (isnan(h) || isnan(t)) {
      Serial.println("Gagal membaca dari sensor DHT!");
      return;
    }

    float features[2] = {t, h};

    int labelIndex = model.predict(features);
    String comfortLabel = labels[labelIndex];

    snprintf(msg, 150, "{\"temp\":%.2f, \"hum\":%.2f, \"comfort_label\":\"%s\", \"comfort_index\":%d}", 
             t, h, comfortLabel.c_str(), labelIndex);

    Serial.print("Publish pesan: ");
    Serial.println(msg);
    client.publish(dht_topic, msg);
  }
}