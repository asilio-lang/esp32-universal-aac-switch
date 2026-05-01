# Prototyping 

To begin with, I will be working with two Uno style Wemos D1 R32 and the basic sketches provided by espressif, namely the WiFiClientBasic sketch and the WiFiAccessPoint sketch. Ultimately, I will switch over to the smaller esp32 nano after prototyping with the larger devices. The goal will be 3 total esp32 devices, two to act as the wireless switches (or more potentially) and one to act as the Wifi Access point and use a 3.5mm jack to transmit the button press to either the A or B 3.5mm jack on the AAC device. 

I will be using a PRC Accent device for the target device. Based on a multimeter probe, the 3.5 mm jack holds a 3.3v and when connected to ground, will register a button press. 

I will use two P2N2222A NPN transistors to act as relays to trigger the switch. 

Per the spec sheet for the P2N222A, the transistor is fully on when Base-Emitter voltage $V_{BE} > 0.6v$ with a maximum of 1.2v permitted, collector current $I_C = 150$ mA and base current $I_B=15$ mA.

Suppose we wish to calculate the Base resistor ($R_b$) required to switch the NPN transistor "ON", given that the input voltage is $V_{in}=3.3v$ (provided by the Arduino Nano ESP32 per datasheet) and that we wish to limit the currents to $I_C = 4mA$  and $I_B=20\mu A$:

$$R_B=\frac{V_{in}-V_{BE}}{I_B}=\frac{3.3-0.6}{20\times 10^{-6}}=130k\Omega$$

The next lowest resistor I have on hand would be $100k\Omega$ and would ensure that the transistor is fully saturated into the "ON" state with the 3.3v applied while limiting the current through the collector and base. 