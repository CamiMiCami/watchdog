//OneWire & DallasTemperature Library for DS1820
#include <OneWire.h>
#include <DallasTemperature.h>

#define TEMP 18
#define POWER_LED 12
#define POWER_BTN 2
#define RESET_BTN 7

unsigned long start;
String input;

OneWire oneWire(TEMP);
DallasTemperature sensors(&oneWire);
DeviceAddress deviceAddress;

String version = __TIMESTAMP__;

bool temperatureSensorFound = false;

bool identificationBlinkActive = false;
bool identificationLedState = false;

unsigned long lastIdentificationBlink = 0;

const unsigned long IDENTIFICATION_BLINK_INTERVAL = 250;

void updateIdentificationBlink()
{
  if (!identificationBlinkActive)
  {
    return;
  }

  const unsigned long currentTime = millis();

  if (
    currentTime - lastIdentificationBlink
    >= IDENTIFICATION_BLINK_INTERVAL
  )
  {
    lastIdentificationBlink = currentTime;
    identificationLedState =
      !identificationLedState;

    digitalWrite(
      LED_BUILTIN,
      identificationLedState ? HIGH : LOW
    );
  }
}

void fixedOut ()
{
  pinMode( 5, OUTPUT);
  digitalWrite(5, HIGH);
  pinMode( 6, OUTPUT);
  digitalWrite(6, LOW);
  pinMode( 9, OUTPUT);
  digitalWrite(9, HIGH);
  pinMode( 10, OUTPUT);
  digitalWrite(10, LOW);
  pinMode( 17, OUTPUT);
  digitalWrite(17, LOW);
  pinMode( 19, OUTPUT);
  digitalWrite(19, HIGH);
}

void setup()
{
  // set fixed output voltage
  fixedOut();

  //set Pins for the control
  pinMode( POWER_BTN, OUTPUT);
  pinMode( RESET_BTN, OUTPUT);
  pinMode( POWER_LED, INPUT);
  
  // initialise the buttons:
  //            -LOW  = released
  //            -HIGH = pushed
  digitalWrite( POWER_BTN, LOW);
  digitalWrite( RESET_BTN, LOW);

  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  //start up sensor librarys
  sensors.begin();
  temperatureSensorFound =
  sensors.getAddress(deviceAddress, 0);

  if (temperatureSensorFound) {
  sensors.setResolution(deviceAddress, 9);
  }

  // Initialise the serial connection
  Serial.begin(115200);

  // Wait for a connection before we start to loop
  while (!Serial) {}
}

String status_string;
float temperatur;

void temp()
{
  sensors.requestTemperatures();
  temperatur = sensors.getTempC(deviceAddress);
}

// return the status of the PC
void status()
{
  if (!digitalRead(POWER_LED))
  {
    status_string = "LED on\n";
  }
  else
  {
    status_string = "LED off\n";
  }
  status_string += String(temperatur);
  Serial.println(status_string);
  Serial.flush();
}

void printIdentity()
{
  if (!temperatureSensorFound)
{
  Serial.println("ID ERROR NO_SENSOR");
  return;
}

  Serial.print("ID ");

  for (uint8_t index = 0; index < 8; ++index)
{
  if (deviceAddress[index] < 0x10)
{
  Serial.print('0');
}

  Serial.print(deviceAddress[index], HEX);
}

  Serial.println();
}

// Main loop
void loop()
{
  if (Serial.available())
  {
    String input = Serial.readStringUntil('\n'); //read all data from stream
    input.trim();
    if ( input.equalsIgnoreCase(String("force")) && !digitalRead(POWER_LED))
    {
      //Serial.println("force");
      digitalWrite(POWER_BTN, HIGH);
      start = millis();
      while (!digitalRead(POWER_LED) && ((millis() - start)) < 10000)
      {
        temp();
      }
      digitalWrite(POWER_BTN, LOW);
      status();
    }
    else if ( input.equalsIgnoreCase(String("stop")) && !digitalRead(POWER_LED))
    {
      digitalWrite(POWER_BTN, HIGH);
      start = millis();
      while (!digitalRead(POWER_LED) && ((millis() - start)) < 10000)
      {
        temp();
      }
      digitalWrite(POWER_BTN, LOW);
      status();
    }
    else if ( input.equalsIgnoreCase(String("start")) && digitalRead(POWER_LED))
    {
      digitalWrite(POWER_BTN, HIGH);
      start = millis();
      while (digitalRead(POWER_LED) && ((millis() - start)) < 1000)
      {
        temp();
      }
      digitalWrite(POWER_BTN, LOW);
      status();
    }
    else if ( input.equalsIgnoreCase(String("reset")) && !digitalRead(POWER_LED))
    {
      digitalWrite(RESET_BTN, HIGH);
      delay(500);
      digitalWrite(RESET_BTN, LOW);
      status();
    }
    else if ( input.equalsIgnoreCase(String("version")))
    {
      Serial.print("Firmware was compiled at: ");
      Serial.println(version);
      status();
    }
    else if ( input.equalsIgnoreCase(String("identify")))
    {
      printIdentity();
    }
    else if (input.equalsIgnoreCase(String("blink_start")))
    {
      identificationBlinkActive = true;
      identificationLedState = true;
      lastIdentificationBlink = millis();

      digitalWrite(LED_BUILTIN, HIGH);

      Serial.println("BLINK STARTED");
    }
    else if (input.equalsIgnoreCase(String("blink_stop")))
    {
      identificationBlinkActive = false;
      identificationLedState = false;

      digitalWrite(LED_BUILTIN, LOW);

      Serial.println("BLINK STOPPED");
    }
      }
      updateIdentificationBlink();
      temp();
    }
