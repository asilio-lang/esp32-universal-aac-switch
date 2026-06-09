# Prototyping 

To begin with, I will be working with two Uno style Wemos D1 R32 and the basic sketches provided by espressif, namely the WiFiClientBasic sketch and the WiFiAccessPoint sketch. Ultimately, I will switch over to the smaller esp32 nano after prototyping with the larger devices. The goal will be 3 total esp32 devices, two to act as the wireless switches (or more potentially) and one to act as the Wifi Access point and use a 3.5mm jack to transmit the button press to either the A or B 3.5mm jack on the AAC device. 

I will be using a PRC Accent device for the target device. Based on a multimeter probe, the 3.5 mm jack holds a 3.3v and when connected to ground, will register a button press. 

I will use two P2N2222A NPN transistors to act as relays to trigger the switch. 

Per the spec sheet for the P2N222A, the transistor is fully on when Base-Emitter voltage $V_{BE} > 0.6v$ with a maximum of 1.2v permitted, collector current $I_C = 150$ mA and base current $I_B=15$ mA.

Suppose we wish to calculate the Base resistor ($R_b$) required to switch the NPN transistor "ON", given that the input voltage is $V_{in}=3.3v$ (provided by the Arduino Nano ESP32 per datasheet) and that we wish to limit the currents to $I_C = 4mA$  and $I_B=20\mu A$:

$$R_B=\frac{V_{in}-V_{BE}}{I_B}=\frac{3.3-0.6}{20\times 10^{-6}}=135k\Omega$$

The next lowest resistor I have on hand would be $100k\Omega$ and would ensure that the transistor is fully saturated into the "ON" state with the 3.3v applied while limiting the current through the collector and base. 

With $100k\Omega$ resistor and $3.3v$ input to the base, the current is: $$I_B=\frac{3.3V-0.6V}{100,000}=27\mu A$$ With the maximum gain of $\beta = 300$ per spec sheet, the collector current will be 
$I_C=\beta\times I_B=300\times0.000027=8.8mA$

After building a test rig, measured a 100 Ohm resistance using a Blink on the output pins to trigger the 3.5 mm switch.

Next test, plugging into an old PRC Accent to see if it will trigger.Success, using the WeMos D1 R32, which will have a higher output voltage of 5v, making my previous calculations now off, however, no issues triggering the AAC device.


Testing with the ESP-NOW for the Arduino ESP32:
Server Code:
```
#include <WiFi.h>
#include <esp_now.h>

#define SERVER_MAC_ADDRESS "ec:da:3b:60:02:4c"
#define A_PIN 2
#define B_PIN 3

typedef struct struct_message{
  bool A;
  bool B;
} struct_message;

struct_message myData;

void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len){
  memcpy(&myData, incomingData, sizeof(myData));
  //Serial.print("A: ");Serial.print(myData.A);Serial.print("  B: ");Serial.println(myData.B);
}

void setup() {
  pinMode(A_PIN, OUTPUT);
  pinMode(B_PIN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_BLUE, OUTPUT);
  digitalWrite(A_PIN,LOW);
  digitalWrite(B_PIN,LOW);
  //Serial.begin(115200);
  //if(!Serial) delay(3000);

  WiFi.mode(WIFI_STA);

 // Serial.println(WiFi.macAddress());

  if(esp_now_init()!=ESP_OK){
  //  Serial.println("Error initializing ESP-NOW");
    return;
  }

  esp_now_register_recv_cb(OnDataRecv);
}

void loop() {
  if(myData.A){
    digitalWrite(LED_RED, LOW);
    digitalWrite(A_PIN, HIGH);
  }else{
    digitalWrite(LED_RED, HIGH);
    digitalWrite(A_PIN, LOW);
  }
  if(myData.B){
    digitalWrite(LED_BLUE, LOW);
    digitalWrite(B_PIN, HIGH);
  }else{
    digitalWrite(LED_BLUE, HIGH);                                     
    digitalWrite(B_PIN,LOW);
  }
}
```

Client Code:
```
#include <esp_now.h>
#include <WiFi.h>
#define SERVER_MAC_ADDRESS "ec:da:3b:60:02:4c"
#define A_PIN 2
#define B_PIN 3

typedef struct struct_message{
  bool A;
  bool B;
} struct_message;

struct_message myData;

uint8_t serverAddress[] = {0xEC, 0xDA, 0x3B, 0x60, 0x02, 0x4C};
esp_now_peer_info_t peerInfo;

void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status){
 // Serial.print("\r\nLast Packet Send Status: \t");
 // Serial.println(status==ESP_NOW_SEND_SUCCESS?"Delivered":"Failed");
 // Serial.print("A: ");Serial.print(myData.A);Serial.print("  B: ");Serial.println(myData.B);
  myData.A = false;
  myData.B = false;
}

bool triggerA=false;
bool triggerB=false;

unsigned long lastADebounceTime = 0;
unsigned long lastBDebounceTime = 0;
unsigned long debounceDelay = 50;
bool A_Timer_Started = false;
bool B_Timer_Started = false;


void fallingA(){
  if(!A_Timer_Started){
    lastADebounceTime = millis();
    A_Timer_Started = true;
  }
  if((millis()-lastADebounceTime)>debounceDelay){
   // Serial.println("falling A");
    myData.A = true;
    A_Timer_Started = false;
  }
  
}

void fallingB(){
  if(!B_Timer_Started){
    lastBDebounceTime = millis();
    B_Timer_Started = true;
  }
  if((millis()-lastBDebounceTime)>debounceDelay){
   // Serial.println("falling A");
    myData.B = true;
    B_Timer_Started = false;
  }
}
void setup() {
 // Serial.begin(115200);

  attachInterrupt(A_PIN, fallingA, FALLING);
  attachInterrupt(B_PIN, fallingB, FALLING);

  WiFi.mode(WIFI_STA);

  if(esp_now_init()!=ESP_OK){
    //Serial.println("Error Initializing ESP-NOW");
    return;
  }

  esp_now_register_send_cb(onDataSent);

  memcpy(peerInfo.peer_addr, serverAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if(esp_now_add_peer(&peerInfo)!=ESP_OK){
   // Serial.println("Failed to Add Peer");
    return;
  }
  myData.A=false;
  myData.B=false;
}

void loop() {


  esp_err_t result = esp_now_send(serverAddress, (uint8_t *)&myData, sizeof(myData));

  if(result==ESP_OK){
    //Serial.println("Sent with success");
  }else{
   // Serial.println("Error sending data");
  }
  delay(50);
}
```