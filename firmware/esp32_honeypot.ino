#include <WiFi.h>
#include <WebServer.h>
#include <PubSubClient.h>
#include "config.h"

WebServer server(80);
WiFiClient espClient;
PubSubClient mqtt(espClient);

// Halaman login palsu agar dikira web admin IP camera beneran
const char* htmlLogin = R"rawliteral(
<!DOCTYPE html>
<html>
<head><title>IPCam Admin Login</title></head>
<body style="font-family: Arial; text-align: center; margin-top: 80px;">
  <h2>Network Camera Management</h2>
  <form action="/login" method="POST">
    <input type="text" name="username" placeholder="Username" required><br><br>
    <input type="password" name="password" placeholder="Password" required><br><br>
    <button type="submit">Login</button>
  </form>
</body>
</html>
)rawliteral";

void konekMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Konek ke MQTT broker...");
    if (mqtt.connect(SENSOR_ID)) {
      Serial.println("terhubung.");
    } else {
      Serial.print("gagal (rc=");
      Serial.print(mqtt.state());
      Serial.println("), coba lagi 3 detik...");
      delay(3000);
    }
  }
}

void kirimAlert(String event, String extra = "") {
  if (!mqtt.connected()) {
    konekMQTT();
  }

  String ip = server.client().remoteIP().toString();
  String ua = server.hasHeader("User-Agent") ? server.header("User-Agent") : "unknown";
  ua.replace("\"", "'");

  String payload = "{\"sensor\":\"" + String(SENSOR_ID) + "\",";
  payload += "\"event\":\"" + event + "\",";
  payload += "\"attacker_ip\":\"" + ip + "\",";
  payload += "\"user_agent\":\"" + ua + "\"";
  if (extra.length() > 0) {
    payload += "," + extra;
  }
  payload += "}";

  mqtt.publish(MQTT_TOPIC, payload.c_str());
  Serial.println("[ALERT] " + payload);
}

void handleRoot() {
  kirimAlert("HTTP_PORTAL_ACCESS");
  server.send(200, "text/html", htmlLogin);
}

void handleLogin() {
  String user = server.hasArg("username") ? server.arg("username") : "";
  String pass = server.hasArg("password") ? server.arg("password") : "";
  user.replace("\"", "'");
  pass.replace("\"", "'");

  String cred = "\"username\":\"" + user + "\",\"password\":\"" + pass + "\"";
  kirimAlert("CREDENTIAL_BRUTEFORCE_ATTEMPT", cred);

  server.send(401, "text/html", "<h3>401 Unauthorized: Invalid Credentials</h3><a href='/'>Try Again</a>");
}

void handleStatus() {
  kirimAlert("DEVICE_STATUS_PROBE");
  server.send(200, "application/json", "{\"device\":\"IPCam-01\",\"status\":\"online\",\"firmware\":\"v1.0.4\"}");
}

void handleNotFound() {
  kirimAlert("RECON_SCAN_" + server.uri());
  server.send(404, "text/plain", "Not Found");
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.print("Menyambungkan WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi konek, IP: " + WiFi.localIP().toString());

  mqtt.setServer(MQTT_SERVER, MQTT_PORT);

  // WebServer ESP32 nggak nyimpen header secara default, jadi User-Agent harus didaftarin
  const char* headerKeys[] = {"User-Agent"};
  server.collectHeaders(headerKeys, 1);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/login", HTTP_POST, handleLogin);
  server.on("/status", HTTP_GET, handleStatus);
  server.onNotFound(handleNotFound);

  server.begin();
  Serial.println("HTTP ahoneypot jalan di port 80.");
  konekMQTT();
}

void loop() {
  if (!mqtt.connected()) {
    konekMQTT();
  }
  mqtt.loop();
  server.handleClient();
}