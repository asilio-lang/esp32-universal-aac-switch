#include <Arduino.h>
#include <WiFi.h>
#include <NetworkClient.h>
#include <WiFiAP.h>

#define BTN_A 18
#define BTN_B 19
// Set these to your desired credentials.
const char *ssid = "esp32";
const char *password = "greengreenblackpavement";

NetworkServer server(80);

void setup() {
  pinMode(BTN_A, OUTPUT);
  pinMode(BTN_B, OUTPUT);
  digitalWrite(BTN_A,LOW);
  digitalWrite(BTN_B,LOW);

  Serial.begin(115200);
  Serial.println();
  Serial.println("Configuring access point...");

  // You can remove the password parameter if you want the AP to be open.
  // a valid password must have more than 7 characters
  if (!WiFi.softAP(ssid, password)) {
    log_e("Soft AP creation failed.");
    while (1);
  }
  IPAddress myIP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(myIP);
  server.begin();

  Serial.println("Server started");
}

void loop() {
  NetworkClient client = server.accept();  // listen for incoming clients

  if (client) {                     // if you get a client,
    Serial.println("New Client.");  // print a message out the serial port
    String currentLine = "";        // make a String to hold incoming data from the client
    while (client.connected()) {   // loop while the client's connected
      if (client.available()) {     // if there's bytes to read from the client,
        String line = client.readStringUntil('\n');
        Serial.println(line);
        
        if (line.endsWith("GET /A_ON")) {
          digitalWrite(BTN_A, HIGH);  // GET /H turns the LED on
          client.println("Setting A_ON");
        }
        if (line.endsWith("GET /A_OFF")) {
          digitalWrite(BTN_A, LOW);  // GET /L turns the LED off
          client.println("Setting A_OFF");
        }
        if (line.endsWith("GET /B_ON")) {
          digitalWrite(BTN_B, HIGH);  // GET /H turns the LED on
          client.println("Setting B_ON");
        } 
        if (line.endsWith("GET /B_OFF")) {
          digitalWrite(BTN_B, LOW);  // GET /L turns the LED off
          client.println("Setting B_OFF");
        }
      }
    }
    Serial.write("\n");;
    // close the connection
    client.stop();
    Serial.println("Client Disconnected.");
  }
}
