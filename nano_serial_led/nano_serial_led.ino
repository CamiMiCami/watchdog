/*
  First RockPro64 <-> Arduino Nano experiment

  Safety: this sketch changes ONLY the Nano's built-in LED.  It does not use
  the watchdog-board relay pins or any pins connected to a PC.

  Send one of these newline-terminated commands over USB serial at 115200:
    PING
    LED ON
    LED OFF
    LED TOGGLE
    STATUS
*/

const unsigned long SERIAL_BAUD_RATE = 115200;
const size_t COMMAND_BUFFER_SIZE = 32;

char commandBuffer[COMMAND_BUFFER_SIZE];
size_t commandLength = 0;
bool ledIsOn = false;

void setLed(bool turnOn)
{
  ledIsOn = turnOn;
  digitalWrite(LED_BUILTIN, ledIsOn ? HIGH : LOW);
}

void sendStatus()
{
  Serial.print(F("STATUS LED "));
  Serial.println(ledIsOn ? F("ON") : F("OFF"));
}

void handleCommand(const char* command)
{
  if (strcmp(command, "PING") == 0)
  {
    Serial.println(F("HELLO"));
  }
  else if (strcmp(command, "LED ON") == 0)
  {
    setLed(true);
    Serial.println(F("OK LED ON"));
  }
  else if (strcmp(command, "LED OFF") == 0)
  {
    setLed(false);
    Serial.println(F("OK LED OFF"));
  }
  else if (strcmp(command, "LED TOGGLE") == 0)
  {
    setLed(!ledIsOn);
    Serial.print(F("OK LED "));
    Serial.println(ledIsOn ? F("ON") : F("OFF"));
  }
  else if (strcmp(command, "STATUS") == 0)
  {
    sendStatus();
  }
  else
  {
    Serial.print(F("ERROR unknown command: "));
    Serial.println(command);
  }
}

void setup()
{
  pinMode(LED_BUILTIN, OUTPUT);
  setLed(false);

  Serial.begin(SERIAL_BAUD_RATE);
  Serial.println(F("READY nano_serial_led v1"));
}

void loop()
{
  while (Serial.available() > 0)
  {
    const char received = static_cast<char>(Serial.read());

    // A command is complete when the RockPro64 sends a newline.
    if (received == '\n')
    {
      commandBuffer[commandLength] = '\0';

      // Ignore an empty line (and the optional '\r' from CRLF line endings).
      if (commandLength > 0)
      {
        handleCommand(commandBuffer);
      }
      commandLength = 0;
    }
    else if (received != '\r')
    {
      if (commandLength < COMMAND_BUFFER_SIZE - 1)
      {
        commandBuffer[commandLength++] = received;
      }
      else
      {
        // Reject an overlong command rather than writing beyond the buffer.
        commandLength = 0;
        Serial.println(F("ERROR command too long"));
      }
    }
  }
}
