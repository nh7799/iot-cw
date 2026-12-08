// Arduino receiver skeleton
#include <LoRa.h>
#define LORA_BAND 868E6

// the xor key assigned
String xorKey = "E89";

unsigned long now;
bool ledState = false;

String encryptedMessage;

// initialisation of variables for the clock
unsigned long prevMillis = 0;
// interval for managing the internal clock
const long interval = 1000;

int seconds = 0;
int minutes = 30;
int hours = 22;

unsigned long ledStartMillis = 0;
int ledInterval = 100;
int receivedIntrusions = 0;

void xorEncryptDecrypt(String& message) {
  // & is to ensure that the original variable is updated
  for (int i = 0; i < message.length(); i++) {
    message[i] = message[i] ^ xorKey[i % xorKey.length()];
  }
}

void setup() {
  // Initialize hardware and communication here.
  Serial.begin(9600);
  initialiseHardware();
}

void loop() {
  // Read and process incoming data here.
  now = millis();
  String receivedMessage = tranceivePacket();
  // if no message is received
  if (receivedMessage.length() < 1) {
    // for each second
    if (now - prevMillis >= interval) {
      String timestamp = generateTimestamp();
      Serial.println(timestamp + " | No intrusion");
    }
  } else {
    
    // execute the below if a message is tranceived
    // set the led state to true
    ledState = true;
    // set the led start timer to now(current millis) (set the start millis of
    // led to now)
    ledStartMillis = now;
    // get the timestamp using the generateTimestamp function which returns a
    // string containing hours,minutes and seconds of the internal clock
    // the functionality for detecting replay attacks
    // function responsible for extracting the total number of intrusions from
    // the decrypted text the --> function returns an integer
    int extractedIntrusions = (extractIntrusionCounter(receivedMessage));
    // compare both internally managed counter and received counter to ensure
    // the program only resoponds to an actual intrusion
    // if a replay attack is detected then return and stop executing the rest of
    // the program.
    if (extractedIntrusions < receivedIntrusions) {
      Serial.println("replay attack detected, aborting!!!");
    }
    else{
    receivedIntrusions++;
    
    String timestamp = generateTimestamp();
    Serial.print("\n\n");
    // print the received message including cyphertext, plaintext etc.
    Serial.println(timestamp + " | Intrusion packet received.");
    Serial.println("\n========Encrypted message in HEX===========");
    for (int i = 0; i < encryptedMessage.length(); i++) {
      // print each encrypted char in HEX for the entire string
      Serial.print((uint8_t)encryptedMessage[i], HEX);
      // print a space between each hex digit
      Serial.print(" ");
    }
    Serial.print("\n");
    Serial.print(receivedMessage);
    Serial.print("RSSI = ");
    // print the RSSI
    Serial.print(LoRa.packetRssi());
    Serial.println(" dBm");
    Serial.print("SNR = ");
    // print the SNR
    Serial.print(LoRa.packetSnr());
    Serial.println(" dB");
    Serial.print("=================\n\n");
  }
  }
  // repeatedly update the internal clock in the loop
  updateClock(now);
  // make sure the led state is updated after a certain period to ensure it only
  // remain on for a brief period.
  manageLed(now);
}

int extractIntrusionCounter(String receivedMessage) {
  // find the exact position of the Intrusions text
  int intrusionIndexExtract = receivedMessage.indexOf("Intrusions:");
  // extract the string that begins with intrusions and ends with the \n ->
  // newline character
  String extractedString = receivedMessage.substring(
      intrusionIndexExtract,
      receivedMessage.indexOf("\n", intrusionIndexExtract));
  String extractedInt = extractedString.substring(extractedString.indexOf(" "));
  // trim all the spaces
  extractedInt.replace(" ", "");

  // convert the string counter to a int
  return extractedInt.toInt();
}

// a function to initilaise the hardware
void initialiseHardware() {
  pinMode(LED_BUILTIN, OUTPUT);
  initialiseLoraWAN();
}
// a function to manage the state of the led to ensure it turns off after a
// brief period which will be called in the loop repeatedly
void manageLed(unsigned long now) {
  // turn on the led if a packet is tranceived and the timer with which it
  // relies on to remain on has not yet expired
  if (ledState && (now - ledStartMillis < ledInterval)) {
    digitalWrite(LED_BUILTIN, HIGH);
  } else {
    digitalWrite(LED_BUILTIN, LOW);
    ledState = false;
  }
}

String tranceivePacket() {
  // construct the message to be returned
  String receivedMessage = "";

  // receive the packet from the sender
  int packetSize = LoRa.parsePacket();
  // if packet size is valid and a message is received from the sender
  if (packetSize) {
    while (LoRa.available()) {
      // read the lora packet byte by byte and convert to char
      // append each char to the string
      receivedMessage += (char)LoRa.read();
    }
    // encrypt the message received (modifies the original string -
    // receivedMessage)
    encryptedMessage = receivedMessage;  // save a copy of encrypted message
    xorEncryptDecrypt(receivedMessage);
  }
  // return the message (if no packet has been tranceived then return the empty
  // string)
  return receivedMessage;
}

void initialiseLoraWAN() {
  if (!LoRa.begin(LORA_BAND)) {
    while (1);  // stops the entire program by continously looping forever if
                // lora fail to respond as without it the objective of the
                // program would not be satisfied
  }
}
// a function to update the internal clock
void updateClock(unsigned long now) {
  // responsible for updating the internal clock using non blocking millis.
  if (now - prevMillis >= interval) {
    prevMillis += interval;
    // call the incrementTime function every second to update the internal clock
    incrementTime();
  }
}

// function reponsible for updating and managing the internal clock
void incrementTime() {
  seconds++;
  if (seconds >= 60) {
    seconds = 0;
    minutes++;
    if (minutes >= 60) {
      minutes = 0;
      hours++;
      if (hours >= 24) {
        hours = 0;  // reset after a full day
      }
    }
  }
}
// a function to add leading zero to a number it has been given - int -> such as
// hours minuts or seconds and returns a string value
String addLeadingZero(int value) {
  String returnStr = "";
  if (value < 10) {
    returnStr = "0" + String(value);
  } else {
    returnStr = String(value);
  }
  return returnStr;
}
// generate the timestamp containing hours minutes and seconds. -> returns a
// string containing -> hours:minutes:seconds
String generateTimestamp() {
  String hrs = addLeadingZero(hours);
  String mins = addLeadingZero(minutes);
  String secs = addLeadingZero(seconds);
  return hrs + " : " + mins + " : " + secs;
}
