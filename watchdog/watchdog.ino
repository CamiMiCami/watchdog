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

  //start up sensor librarys
  sensors.begin();
  sensors.getAddress(deviceAddress, 0);
  sensors.setResolution(9);

  // Initialise the serial connection
  Serial.begin(115200);

  // Wait for a connection before we start to loop
  while (!Serial) {}
}

String status_string;

// return the status of the PC
void status()
{
  if (!digitalRead(POWER_LED))
  {
    status_string = "LED on\t\t";
  }
  else
  {
    status_string = "LED off\t\t";
  }
  sensors.requestTemperatures();
  status_string += String(sensors.getTempC(deviceAddress));
  Serial.println(status_string);
  Serial.flush();
}

// Main loop
void loop()
{
  if (Serial.available())
  {
    String input = Serial.readString(); //read all data from stream
    input.trim();
    if ( input.equalsIgnoreCase(String("force")) && !digitalRead(POWER_LED))
    {
      //Serial.println("force");
      digitalWrite(POWER_BTN, HIGH);
      start = millis();
      while (!digitalRead(POWER_LED) && ((millis() - start)) < 10000){}
      digitalWrite(POWER_BTN, LOW);
    }
    else if ( input.equalsIgnoreCase(String("stop")) && !digitalRead(POWER_LED))
    {
      digitalWrite(POWER_BTN, HIGH);
      start = millis();
      while (!digitalRead(POWER_LED) && ((millis() - start)) < 1000){}
      digitalWrite(POWER_BTN, LOW);
    }
    else if ( input.equalsIgnoreCase(String("start")) && digitalRead(POWER_LED))
    {
      digitalWrite(POWER_BTN, HIGH);
      start = millis();
      while (digitalRead(POWER_LED) && ((millis() - start)) < 1000){}
      digitalWrite(POWER_BTN, LOW);
    }
    else if ( input.equalsIgnoreCase(String("reset")) && !digitalRead(POWER_LED))
    {
      digitalWrite(RESET_BTN, HIGH);
      delay(500);
      digitalWrite(RESET_BTN, LOW);
    }
    Serial.print(input + "\t\t");
    status();
  }  
}
