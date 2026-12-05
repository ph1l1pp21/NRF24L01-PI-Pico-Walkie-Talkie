//works with tx_pico_walkietalkie V4

#include <SPI.h>
#include "RF24.h"
#include <ADCInput.h>
#include <I2S.h>

// GPIO pin numbers
#define pBCLK 0
#define pWS (pBCLK+1)
#define pDOUT 2

// Create the I2S port using a PIO state machine
I2S i2s(OUTPUT, pBCLK, pDOUT);

static const uint16_t ADC_BUFFER_SIZE = 32;
int8_t inputbuffer[5][ADC_BUFFER_SIZE];
int16_t outputbuffer[256] = {0};

const int frequency = 440; // frequency of square wave in Hz
const int amplitude = 500; // amplitude of square wave
const int sampleRate = 8000; // minimum for UDA1334A
const int halfWavelength = (sampleRate / frequency); // half wavelength of square wave
int16_t sample = amplitude; // current sample value
int count = 0;
int fill = 0;
int retrycounter = 0;
static int32_t dc = 2048 << 8;  // laufender Mittelwert (Q8) zum Entfernen des Gleichanteils
int8_t text[32] = {};
uint32_t inp = 0, outp = 0;
uint32_t a = 0, b = 0, c = 0, d = 0;
bool firstrx = false;
bool firsttx = true;

const int LOUDER_BUTTON = 4;
const int QUITER_BUTTON = 3;
const int PTT_BUTTON = 5;
const int LED = 6;



//int a = ADC_BUFFER_SIZE;
RF24 radio(20, 17); // (CE, CSN)

const byte address[6] = "1RF24"; // address / identifier

unsigned long lastblink = 0;
unsigned long lasttx = 0;

ADCInput adc(A0);                 // GP26

int  gain = 5;

void setup() {
  pinMode(LED, OUTPUT);
  pinMode(LOUDER_BUTTON, INPUT_PULLUP);
  pinMode(QUITER_BUTTON, INPUT_PULLUP);
  pinMode(PTT_BUTTON, INPUT_PULLUP);
  Serial.begin(115200);
  // while (!Serial) {
  //   //some boards need to wait to ensure access to serial over USB
  // }
  if(!radio.begin()){
    Serial.println("nRF24L01 module not connected!");
    while(1){}
  }
  else 
    Serial.println("nRF24L01 module connected!");

  /* Set the data rate:
   * RF24_250KBPS: 250 kbit per second
   * RF24_1MBPS:   1 megabit per second
   * RF24_2MBPS:   2 megabit per second
   */
  radio.setDataRate(RF24_250KBPS);

  /* Set the power amplifier level rate:
   * RF24_PA_MIN:   -18 dBm
   * RF24_PA_LOW:   -12 dBm
   * RF24_PA_HIGH:   -6 dBm
   * RF24_PA_MAX:     0 dBm (default)
   */
  radio.setPALevel(RF24_PA_HIGH); // sufficient for tests side by side 
   
   /* Set the channel x with x = 0...125 => 2400 MHz + x MHz 
   * Default: 76 => Frequency = 2476 MHz
   * use getChannel to query the channel
   */
  radio.setChannel(100);
  
  radio.openReadingPipe(0,address); // set the address
  radio.startListening(); // set as receiver

  /* The default payload size is 32. You can set a fixed payload size which 
   * must be the same on both the transmitter (TX) and receiver (RX)side. 
   * Alternatively, you can use dynamic payloads, which need to be enabled 
   * on RX and TX. 
   */
  //radio.setPayloadSize(11);
  //radio.enableDynamicPayloads();

  i2s.setBitsPerSample(16);

  // start I2S at the sample rate with 16-bits per sample
  if (!i2s.begin(sampleRate)) {
    Serial.println("Failed to initialize I2S!");
    while (1); // do nothing
  }

  adc.setBuffers(4, 64);
  adc.begin(sampleRate);


}

int16_t alaw_expand(uint8_t u_val) {
   uint8_t sign = 0x00;
   uint8_t position = 0;
   int16_t decoded = 0;
   u_val^=0x55;
   if(u_val&0x80)
   {
      u_val&=~(1<<7);
      sign = -1;
   }
   position = ((u_val & 0xF0) >>4) + 4;
   if(position!=4)
   {
      decoded = ((1<<position)|((u_val&0x0F)<<(position-4))
                |(1<<(position-5)));
   }
   else
   {
      decoded = (u_val<<1)|1;
   }
   return (sign==0)?(decoded):(-decoded);
}

uint8_t alaw_compress(int16_t pcm_val) {
   const uint16_t ALAW_MAX = 0xFFF;
   uint16_t mask = 0x800;
   uint8_t sign = 0;
   uint8_t position = 11;
   uint8_t lsb = 0;
   if (pcm_val < 0)
   {
      pcm_val = -pcm_val;
      sign = 0x80;
   }
   if (pcm_val > ALAW_MAX)
   {
      pcm_val = ALAW_MAX;
   }
   for (; ((pcm_val & mask) != mask && position >= 5); mask >>= 1, position--);
   lsb = (pcm_val >> ((position == 4) ? (1) : (position - 4))) & 0x0f;
   return (sign | ((position - 4) << 4) | lsb) ^ 0x55;
}

void rx(){
  if(radio.available() && (fill<5)){
    a = micros();
    lastblink = millis();
    //byte len = radio.getDynamicPayloadSize();
    radio.read(&inputbuffer[inp], 32);
    inp = (inp+1) & 3;
    fill++;
    b = micros();
  }
  
  if((fill>=3) && i2s.availableForWrite()>=128){
    c = micros();
    for(int i = 0; i<ADC_BUFFER_SIZE; i++){
      int16_t samp = alaw_expand(inputbuffer[outp][i])*gain;
      if(samp > 32000){
        samp = 32000;
      }
      if(samp < -32000){
        samp = -32000;
      }
      i2s.write(samp);
      i2s.write(samp);
    }
    fill--;
    outp = (outp+1) & 3;
    d = micros();
  }
}

void tx(){
  int8_t samplebuff[32] = {};
  bool tx = false;
  //Serial.println(sizeof(text));  
  while(!digitalRead(PTT_BUTTON)){
    
    //a = micros();
    if(fill<32){
      int raw = adc.read();
      dc += ((raw << 8) - dc) >> 10;
      int32_t s = (((raw << 8) - dc) >> 8);
      samplebuff[fill] = alaw_compress(s);
      fill++;
      //Serial.println(fill);
    }
    else if(fill>31){
      a = micros();
      //Serial.println(a-b);
      b = micros();
      if(!radio.write(&samplebuff, sizeof(samplebuff), 0)){
        //Serial.print("noack ");
        //Serial.println(retrycounter);
        retrycounter++;
      }
      else{
        //Serial.println("succes");
        fill=0;
        tx = true;
      }
    }
    c++;
    //Serial.println(c);
      
    //digitalWrite(LED_BUILTIN, LOW);
    lastblink = millis();
    lasttx = micros();
      
    
    //b = micros();
    //Serial.println(b-a);
    if(tx){
      tx = false;
      //Serial.println("tx");
    }
  }
}


void loop() {
  //Serial.println(!digitalRead(PTT_BUTTON));
  if(!digitalRead(PTT_BUTTON)){
    if(firsttx){
      radio.openWritingPipe(address); // set the address
      radio.stopListening(); // set as transmitter
      firsttx = false;
      firstrx = true;
    }
    tx();
  }
  else{
    if(firstrx){
      radio.openReadingPipe(0,address); // set the address
      radio.startListening(); // set as receiver
      firstrx = false;
      firsttx = true;
    }
    rx();
  }
  
  
  if(millis()>lastblink+1000){
    digitalWrite(LED, HIGH);
    delay(100);
    digitalWrite(LED, LOW);
    delay(100);
    digitalWrite(LED, HIGH);
    delay(100);
    digitalWrite(LED, LOW);
    lastblink = millis();
  }

  if(!digitalRead(LOUDER_BUTTON)){
    if(gain<100){
      gain += 5;
    }
    int tim = millis()+100;
    unsigned long count2 = 0;
    while(millis()<tim){
      if (count2 % halfWavelength == 0) {
    // invert the sample every half wavelength count multiple to generate square wave
        sample = -1 * sample;
      }

      // write the same sample twice, once for left and once for the right channel
      i2s.write(sample);
      i2s.write(sample);

    // increment the counter for the next sample
      count2++;
    }
  }

  if(!digitalRead(QUITER_BUTTON)){
    if(gain>9){
      gain -= 5;
    }
    int tom = millis()+100;
    unsigned long count3 = 0;
    while(millis()<tom){
      if (count3 % halfWavelength == 0) {
    // invert the sample every half wavelength count multiple to generate square wave
        sample = -1 * sample;
      }

      // write the same sample twice, once for left and once for the right channel
      i2s.write(sample);
      i2s.write(sample);

    // increment the counter for the next sample
      count3++;
    }
  }
  
  // Serial.print("radio time ");
  // Serial.print(b-a);
  // Serial.print(" audio time ");
  // Serial.println(d-c);
}