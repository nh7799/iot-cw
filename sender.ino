// Arduino receiver skeleton
#include <DHT.h>
#include <LoRa.h>

// the pin which the DHT22 sensor is attached to
#define DHTPIN 6
// initialise the DHT22
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// the approved band that is allowed to be used in EU for transmission
#define LORA_BAND 868E6
String xorKey = "E89";
// counts the total number of intrusions
int intrusionCounter = 0;
// initilaisation of TCRT5000 pin
#define intruderSensePin 7
// defines what count as a object from the sensor
#define defaultObjectDetectState LOW
// setup the intruder debounce such that the intrusion does not cause repeated
// readings -> millis
#define intruderDebounceMillis 30
int intrusionSensorState = 0;
bool intruderDetected;
// record the last intrusion millis
unsigned long lastIntrusionMillis = 0;
unsigned long now;
static bool objectPresent = false;
static bool prevSensorReading;

// initialisation of variables for the clock
unsigned long prevMillis = 0;
const long interval = 1000;
int seconds = 0;
int minutes = 30;
int hours = 22;

void setup() {
  Serial.begin(9600);
  initilaiseHardware();
  prevSensorReading = digitalRead(intruderSensePin);
}
void loop() {
  // run the internal timer
  now = millis();
  // update the internal clock continously
  updateClock(now);
  // the main function responsible for detecting intrusion -> saved to the
  // intruderDetected variable that is accessible from anywhere of the program
  intruderDetected = detectIntrusion();
  // if intruder is detected in the clean room
  if (intruderDetected) {
    // update the intrusion counter
    // retrieve the temperature and humidity from the dht22 sensor
    String dhtReading = readDHT22();
    // deconstruct the returned string to get the relavant readings
    int commaIndex = dhtReading.indexOf(",");
    String temperature = dhtReading.substring(0, commaIndex);
    String humidity = dhtReading.substring(commaIndex + 1);
    updateCounter();

    // retrieve the timestamp
    String currentTime = generateTimestamp();

    // get current intrusion count
    String currentIntrusionCount = getIntrusionCount();
    // get the constructed message that is scheduled to be transmitted.
    String transmitMessage = constructMessage(
        temperature, humidity, currentTime, currentIntrusionCount);
    // print the message to the
    Serial.println(transmitMessage);
    transmitPacket(transmitMessage);
  }
}
void initilaiseHardware() {
  initialiseDHT();       // initialsies the dht sensor
  initialiseTCRT5000();  // initialises the TCRT5000 sensor
  initialiseLoraWAN();   // initialses the lorawan protocol
}
void updateClock(unsigned long now) {
  if (now - prevMillis >= interval) {
    prevMillis += interval;
    incrementTime();
  }
}
boolean detectIntrusion() {
  // capture the current state of the cleanroom only after the debounce period
  // expires read the TCRT5000 sensor state
  intrusionSensorState = digitalRead(intruderSensePin);
  // if an object is detected
  if (prevSensorReading != intrusionSensorState) {
    prevSensorReading =
        intrusionSensorState;  // update the previous sensor reading to the
                               // newest sensor reading
    lastIntrusionMillis =
        now;  // reset the timer everytime a state change occurs
  }
  // check if the state remain unchanged for a fixed period to ensure it is
  // stable enough to count as a actual reading than a sensor producing sudden
  // fluctuations.
  if ((now - lastIntrusionMillis >= intruderDebounceMillis)) {
        if (intrusionSensorState == defaultObjectDetectState) {
      // set the variable to acknowledge the object that is actively present
      if (objectPresent == false) {
        // if not a debounce then -> update the last intrusion millis with the
        // current millis
        objectPresent = true;
        return true;
      }

    } else {
      // update the variable to indicate that the object is no longer present
      objectPresent = false;
    }
  }
  return false;
}

// the function responsible for reading the temperature and humidity from the
// DHT22 sensor
String readDHT22() {
  // temporary construct a variable to hold the final string
  String resultString = "";
  // read the dht temperature
  float temperature = dht.readTemperature();
  // read the dht humidity
  float humidity = dht.readHumidity();
  // if the sensor readings (i.e temperature is valid) -> then proceed
  if (!isnan(temperature)) {
    // convert the temperature and humidty in to a string with a rounded value
    // to 2 decimal points
    String temp = String(temperature, 2);
    String humid = String(humidity, 2);
    resultString = temp + "," + humid;
  } else {
    // if the temperature readings are not valid then return the following
    // format
    resultString = "ERROR,ERROR";
  }
  return resultString;
}

// the function responsible for constructing the final message that is to be
// transmitted including temperature, humidity etc. -> return type is String
String constructMessage(String temp, String humidity, String timestamp,
                        String intrusions) {
  String finalStr = "====== INTRUSION REPORT ======\n";
  finalStr += "Temperature: " + temp + "\n";
  finalStr += "Humdity: " + humidity + '\n';
  finalStr += "Timestamp: " + timestamp + '\n';
  finalStr += "Total Intrusions: " + intrusions + '\n';
  finalStr += "====== END OF REPORT ======\n";

  return finalStr;
}

// the main function responsible for transmitting the packet
void transmitPacket(String& transmitMessage) {
  // first encrypt the entire message using xorEncryptDecrypt function
  xorEncryptDecrypt(transmitMessage);
  // start the radio hardware
  LoRa.beginPacket();
  // start transmitting the packet
  LoRa.print(transmitMessage);
  // end transmitting the packet and turn off the radio hardware
  LoRa.endPacket();
}

// a function for updating the counter
void updateCounter() { intrusionCounter++; }

void initialiseDHT() { dht.begin(); }  // initialise the DHT
void initialiseTCRT5000() {
  pinMode(intruderSensePin, INPUT);
}  // initialise the TCRT5000

// initialise the lora wan hardware
void initialiseLoraWAN() {
  if (!LoRa.begin(LORA_BAND)) {
    while (1);  // stops the entire program by continously looping forever if
                // lora fail to respond
  }
}

void xorEncryptDecrypt(String& message) {
  // & is to ensure that the original variable is updated
  for (int i = 0; i < message.length(); i++) {
    // since the key is a string it must be cycled through the entire message
    // char by char to encrypt
    message[i] = message[i] ^ (xorKey[i % xorKey.length()]);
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
// a function to return the current intrusion count since the start of the
// program
String getIntrusionCount() { return String(intrusionCounter); }
