# NRF24L01-PI-Pico-Walkie-Talkie

<img width="400" height="494" alt="image" src="https://github.com/user-attachments/assets/aba87281-9cd1-42f8-a0a3-8f522daa14b6" />

This Project is about creating a NRF24L01 based Walkie Talkie with the Raspberry Pi Pico

It relied heavily on the work by 101Things (https://github.com/dawsonjon/101Things/tree/master/23_walkie_talkie)

I always loved radios and radio communication, which led to searching for easy, arduino based solutions. As i had a few Raspberry Pi Pico W's laying around, and some experience with them inside the Arduino IDE as well,
i chose them as Base Microcontroller. Unlike in the mentioned Project by 101Things, who used the WiFi Modules of the Pi Pico W, i wanted something without the need for pairing. I want to be able to theoretically communicate with
an endless number of devices, like normal walkie talkies or a radio station, so i thought pairing will get in the way of that. As i thought about using NRF24L01 in the past, i already had some modules with LNA+PA and the external antenna as well
es the ones with a breadboard antenna.

## Parts
+ Raspberry Pi Pico W
+ NRF24L01+LNA+PA with Antenna and additional 220uF Capacitor
+ 2W Speaker
+ MAX98357A I2S Amplifier
+ MAX4466 Microphone Module with 220uF Capacitor and 1kOhm Resistor
+ Tripple AA Battery Holder
+ 3 Push Buttons
+ 1 1206 SMD LED (with presolderd wires)
+ Wires and Resistores

## NRF24L01+LNA+PA
It is absolutely important to use ~220uF Capacitors on the V+ and GND Pin, especially on the LNA+PA Modules and with higher power output!
I struggled for a long time and was not able to get reliable Data transmission, but the capacitors did the trick. I also added shielding
with aluminium foil to one of the modules (dont forget to protect it with isolation tape first!), but noticed no difference.

## Range Test
Not done yet

## Battery Consumption
Not tested yet.
I thought about changing the 3 AA Batterys to one 14500 LiIon Cell, but focused on getting a V1 of this project done first.
Maybe i will test it in the future as V2.

## Picture of the inner workings

<img width="400" height="828" alt="image" src="https://github.com/user-attachments/assets/5c888862-80f4-4d80-80cb-8977eb26df5e" />

I think it's easily recognizable why i thought about changing the battery. As seen, the battery compartment uses a bit more than 50% of the whole casing.
It could be reduced by using AAA batterys or integrating the batterys directly into the case, but i wanted to use the switch provided by the battery case.

To reduce the length of the case, the NRF24L01 pcb is directly above the Pi Pico W. Unfortunately, this makes assembly and dissambly more complicated. You have
to be carefull to protect both pcs from touching each other with metal parts, but a bit of isolating tape should be enough.

The PCBs are all hold in place by tight tolerances and a bit of hot glue. In a more sophisticated version, screws could be used to hold everything together.

As the fit of both halves is not tight enough, a rubber band is used to secure them together (as seen in the picture at the top).
