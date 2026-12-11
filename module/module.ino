#include <WiFiS3.h>
#include <Wire.h>
#include <SensirionI2cScd4x.h>
#include <ArduinoGraphics.h>
#include <Arduino_LED_Matrix.h>
#include "credentials.h"

const char ssid[] = SSID_CRED;
const char pass[] = PASS_CRED;

int status = WL_IDLE_STATUS;

WiFiServer server(80);
SensirionI2cScd4x SCD41_sensor;
ArduinoLEDMatrix matrix;

void setup()
{
	Serial.begin(9600);

	while(!Serial) {}

	pinMode(LED_BUILTIN, OUTPUT);
	
	while(WiFi.status() == WL_NO_MODULE)
	{
		Serial.println("Communication with WiFi module failed!");
		
		digitalWrite(LED_BUILTIN, 1);
		delay(500);
		digitalWrite(LED_BUILTIN, 0);
		delay(500);
	}
	
	while(status != WL_CONNECTED)
	{
		Serial.print("Connecting to SSID: ");
		Serial.println(ssid);
		
		status = WiFi.begin(ssid, pass);
		
		delay(10000);
	}
	
	server.begin();
	Wire1.begin();
	SCD41_sensor.begin(Wire1, SCD41_I2C_ADDR_62);
	matrix.begin();

	printWiFiStatus();
	SCD41_sensor.startPeriodicMeasurement();
}


void loop()
{
	playMatrixFrames();
	
	WiFiClient client = server.available();

	if(client)
	{
		boolean currentLineIsBlank = true;

		while(client.connected())
		{
			if(client.available())
			{
				char c = client.read();

				uint16_t co2Concentration;
				float temperature;
				float humidity;

				SCD41_sensor.readMeasurement(co2Concentration, temperature, humidity);
				
				Serial.write(c);

				if (c == '\n' && currentLineIsBlank)
				{
					client.println("HTTP/1.1 200 OK");
					client.println("Content-Type: text/html; charset=UTF-8");
					client.println("Connection: close"); // the connection will be closed after completion of the response
					client.println("Refresh: 5"); // refresh the page automatically every 5 sec
					client.println();
					client.println("<!DOCTYPE HTML>");
					client.println("<html>");

					client.println("Testing");
					client.println("<br>");
					client.print("CO₂ Concentration: ");
					client.print(co2Concentration);
					client.println(" ppm");
					client.println("<br>");
					client.print("Temperature: ");
					client.print(temperature);
					client.println(" °C");
					client.println("<br>");
					client.print("Humidity: ");
					client.print(humidity);
					client.println("%");
					client.println("<br>");

					client.println("</html>");
					break;
				}

				if(c == '\n')
				{
					currentLineIsBlank = true;
				}
				else if (c != '\r')
				{
					currentLineIsBlank = false;
				}
			}
		}

		delay(1);

		client.stop();
	}
}

void printWiFiStatus()
{
	Serial.print("SSID: ");
	Serial.println(WiFi.SSID());

	Serial.print("IP Address: ");
	Serial.println(WiFi.localIP());

	Serial.print("Signal Strength (RSSI): ");
	Serial.print(WiFi.RSSI());
	Serial.println(" dBm");
}

void playMatrixFrames()
{
	matrix.beginDraw();
	matrix.stroke(0xFFFFFFFF);
	
	const char text[] = "   DE KETTINGROKERS";
	matrix.textFont(Font_5x7);
	matrix.textScrollSpeed(100);

	matrix.beginText(0, 1, 0xFFFFFF);
	matrix.println(text);
	matrix.endText(SCROLL_LEFT);

	matrix.endDraw();
}
