#include <SoftwareSerial.h>

SoftwareSerial piSerial(2, 3);

void setup()
{
    Serial.begin(9600);
    piSerial.begin(9600);

    Serial.println("Ready");
}

void loop()
{
    if (piSerial.available())
    {
        byte received = piSerial.read();

        Serial.print("Byte: 0x");

        if (received < 16)
            Serial.print("0");

        Serial.println(received, HEX);
    }
}
