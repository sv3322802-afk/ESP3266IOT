#include <ESP8266WiFi.h>
#include <SocketIOclient.h>

// ============== WIFI CONFIG ==============
const char* ssid     = "Reegan's PC";
const char* password = "reegan@123";

// ============== SOCKET CONFIG ==============
const char* socket_host = "singam.onrender.com";
const uint16_t socket_port = 443;
const char* socket_path = "/socket.io/?EIO=4&transport=websocket&token=esp-secret-123";

// ============== GPIO PINS ==============
#define GPIO5_PIN 5   // D1 
#define GPIO4_PIN 4   // D2

SocketIOclient socketIO;

// ============== COMMAND BUFFER ==============
String incomingCommand = "";
bool newCommand = false;

// ============= SOCKET EVENT HANDLER =============
void socketIOEvent(socketIOmessageType_t type, uint8_t * payload, size_t length) {
  switch (type) {

    case sIOtype_CONNECT:
      Serial.println("[SOCKET.IO] Connected to server");
      socketIO.send(sIOtype_CONNECT, "/");
      break;

    case sIOtype_DISCONNECT:
      Serial.println("[SOCKET.IO] Disconnected");
      break;

    case sIOtype_EVENT: {
      String msg = String((char*)payload);

      Serial.print("[SOCKET.IO] Event: ");
      Serial.println(msg);

      // Store command and process in loop()
      incomingCommand = msg;
      newCommand = true;
      break;
    }

    case sIOtype_ERROR:
      Serial.print("[SOCKET.IO] Error: ");
      if (payload && length) {
        Serial.write(payload, length);
      }
      Serial.println();
      break;

    default:
      break;
  }
}

// ============= SETUP =============
void setup() {
  Serial.begin(9600);
  delay(500);

  pinMode(GPIO5_PIN, OUTPUT);
  pinMode(GPIO4_PIN, OUTPUT);

  digitalWrite(GPIO5_PIN, LOW);
  digitalWrite(GPIO4_PIN, LOW);

  Serial.println();
  Serial.println("Connecting to WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  uint8_t tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 40) {
    delay(500);
    Serial.print(".");
    tries++;
  }

  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi connected! IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi failed to connect!");
  }

  Serial.println("Connecting to Socket.IO server...");
  socketIO.beginSSL(socket_host, socket_port, socket_path);
  socketIO.onEvent(socketIOEvent);
}

// ============= LOOP =============
void loop() {
  socketIO.loop();

  if (newCommand) {
    Serial.println("[PROCESSING COMMAND]");
    Serial.println(incomingCommand);

    // Handle only room_device_update event
    if (incomingCommand.indexOf("\"room_device_update\"") != -1) {

      bool device1 = incomingCommand.indexOf("\"deviceID\":\"Device-1\"") != -1;
      bool device2 = incomingCommand.indexOf("\"deviceID\":\"Device-2\"") != -1;

      bool statusTrue  = incomingCommand.indexOf("\"deviceStatus\":true") != -1;
      bool statusFalse = incomingCommand.indexOf("\"deviceStatus\":false") != -1;

      // Device-1 -> GPIO4
      if (device1) {
        if (statusTrue) {
          Serial.println("Device-1 -> GPIO4 ON");
          digitalWrite(GPIO4_PIN, LOW);
        } else if (statusFalse) {
          Serial.println("Device-1 -> GPIO4 OFF");
          digitalWrite(GPIO4_PIN, HIGH);
        }
      }

      // Device-2 -> GPIO5
      if (device2) {
        if (statusTrue) {
          Serial.println("Device-2 -> GPIO5 ON");
          digitalWrite(GPIO5_PIN, LOW);
        } else if (statusFalse) {
          Serial.println("Device-2 -> GPIO5 OFF");
          digitalWrite(GPIO5_PIN, HIGH);
        }
      }
    }

    newCommand = false;
    incomingCommand = "";
  }
}