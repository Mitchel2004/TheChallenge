#include "WiFiS3.h"
#include "DHT.h"
#include "credentials.h"

const char ssid[] = SSID_CRED;
const char pass[] = PASS_CRED;

int status = WL_IDLE_STATUS;

const int DHT11_digitalPin = 7;
const int MQ3_digitalPin = 4;
const int MQ3_analogPin = A0;

WiFiServer server(80);
DHT dht11(DHT11_digitalPin, DHT11);

void setup()
{
	Serial.begin(9600);

	while(!Serial) {}

	pinMode(LED_BUILTIN, OUTPUT);
	pinMode(MQ3_digitalPin, INPUT);
	pinMode(MQ3_analogPin, INPUT);
	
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
	dht11.begin();

	printWiFiStatus();
}


void loop()
{
	WiFiClient client = server.available();

	if(client)
	{
		boolean currentLineIsBlank = true;

		while(client.connected())
		{
			if(client.available())
			{
				char c = client.read();

				float temperature = dht11.readTemperature();
				float humidity = dht11.readHumidity();
				bool alcoholDetected = !digitalRead(MQ3_digitalPin);
				int alcoholConcentration = analogRead(MQ3_analogPin);

				Serial.write(c);

				if (c == '\n' && currentLineIsBlank)
				{
					client.println("HTTP/1.1 200 OK");
					client.println("Content-Type: text/html; charset=UTF-8");
					// client.println("Connection: close"); // the connection will be closed after completion of the response
					// client.println("Refresh: 5"); // refresh the page automatically every 5 sec
					client.println();
					client.println("<!DOCTYPE HTML>");
					client.println("<html>");

					client.println("Testing");
					client.println("<br>");
					client.print("Temperature: ");
					client.print(temperature);
					client.println(" °C");
					client.println("<br>");
					client.print("Humidity: ");
					client.print(humidity);
					client.println("%");
					client.println("<br>");

					client.println("<br>");
					client.print("Alcohol Detected: ");
					client.println(alcoholDetected ? "Yes" : "No");
					client.println("<br>");
					client.print("Alcohol Concentration: ");
					client.print(alcoholConcentration);
					client.println(" ppm");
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
