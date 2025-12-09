#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include "DHT20.h"
#include <ArduinoJson.h>
#include "Adafruit_seesaw.h"

// Wi-Fi credentials (change before use)
#define WIFI_SSID "Christopher's S25 Edge"
#define WIFI_PASSWORD "funnyPass"


// Azure IoT Hub SAS token
#define SAS_TOKEN "SharedAccessSignature sr=CS147IoTHubGroup4.azure-devices.net%2Fdevices%2F147esp32&sig=Do1YVPfMaohP%2FQ7n7gQlQfY50EugW0iuZmMi2eJVVLU%3D&se=1764988007"

// Azure IoT Hub device info
String iothubName = "CS147IoTHubGroup4";
String deviceName = "147esp32";
String url = "https://" + iothubName + ".azure-devices.net/devices/" +
             deviceName + "/messages/events?api-version=2021-04-12";

// Telemetry interval
#define TELEMETRY_INTERVAL 1500  // 1.5 seconds

// Root CA certificate (CORRECT FORMAT)
const char* root_ca =
"-----BEGIN CERTIFICATE-----\n"
"MIIEtjCCA56gAwIBAgIQCv1eRG9c89YADp5Gwibf9jANBgkqhkiG9w0BAQsFADBh\n"
"MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3\n"
"d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH\n"
"MjAeFw0yMjA0MjgwMDAwMDBaFw0zMjA0MjcyMzU5NTlaMEcxCzAJBgNVBAYTAlVT\n"
"MR4wHAYDVQQKExVNaWNyb3NvZnQgQ29ycG9yYXRpb24xGDAWBgNVBAMTD01TRlQg\n"
"UlMyNTYgQ0EtMTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBAMiJV34o\n"
"eVNHI0mZGh1Rj9mdde3zSY7IhQNqAmRaTzOeRye8QsfhYFXSiMW25JddlcqaqGJ9\n"
"GEMcJPWBIBIEdNVYl1bB5KQOl+3m68p59Pu7npC74lJRY8F+p8PLKZAJjSkDD9Ex\n"
"mjHBlPcRrasgflPom3D0XB++nB1y+WLn+cB7DWLoj6qZSUDyWwnEDkkjfKee6ybx\n"
"SAXq7oORPe9o2BKfgi7dTKlOd7eKhotw96yIgMx7yigE3Q3ARS8m+BOFZ/mx150g\n"
"dKFfMcDNvSkCpxjVWnk//icrrmmEsn2xJbEuDCvtoSNvGIuCXxqhTM352HGfO2JK\n"
"AF/Kjf5OrPn2QpECAwEAAaOCAYIwggF+MBIGA1UdEwEB/wQIMAYBAf8CAQAwHQYD\n"
"VR0OBBYEFAyBfpQ5X8d3on8XFnk46DWWjn+UMB8GA1UdIwQYMBaAFE4iVCAYlebj\n"
"buYP+vq5Eu0GF485MA4GA1UdDwEB/wQEAwIBhjAdBgNVHSUEFjAUBggrBgEFBQcD\n"
"AQYIKwYBBQUHAwIwdgYIKwYBBQUHAQEEajBoMCQGCCsGAQUFBzABhhhodHRwOi8v\n"
"b2NzcC5kaWdpY2VydC5jb20wQAYIKwYBBQUHMAKGNGh0dHA6Ly9jYWNlcnRzLmRp\n"
"Z2ljZXJ0LmNvbS9EaWdpQ2VydEdsb2JhbFJvb3RHMi5jcnQwQgYDVR0fBDswOTA3\n"
"oDWgM4YxaHR0cDovL2NybDMuZGlnaWNlcnQuY29tL0RpZ2lDZXJ0R2xvYmFsUm9v\n"
"dEcyLmNybDA9BgNVHSAENjA0MAsGCWCGSAGG/WwCATAHBgVngQwBATAIBgZngQwB\n"
"AgEwCAYGZ4EMAQICMAgGBmeBDAECAzANBgkqhkiG9w0BAQsFAAOCAQEAdYWmf+AB\n"
"klEQShTbhGPQmH1c9BfnEgUFMJsNpzo9dvRj1Uek+L9WfI3kBQn97oUtf25BQsfc\n"
"kIIvTlE3WhA2Cg2yWLTVjH0Ny03dGsqoFYIypnuAwhOWUPHAu++vaUMcPUTUpQCb\n"
"eC1h4YW4CCSTYN37D2Q555wxnni0elPj9O0pymWS8gZnsfoKjvoYi/qDPZw1/TSR\n"
"penOgI6XjmlmPLBrk4LIw7P7PPg4uXUpCzzeybvARG/NIIkFv1eRYIbDF+bIkZbJ\n"
"QFdB9BjjlA4ukAg2YkOyCiB8eXTBi2APaceh3+uBLIgLk8ysy52g2U3gP7Q26Jlg\n"
"q/xKzj3O9hFh/g==\n"
"-----END CERTIFICATE-----\n";

// ##### Pin definitions and global variables #####
#define MOSFET_PIN 32
#define DRY_THRESHOLD 600
#define SATURATED_THRESHOLD 750
#define UV_SENSOR_PIN 33
#define SENSITIVITY 0.10 // used for voltage calculation in mW/cm^2
#define V_OFFSET 0.02 // offset for voltage
#define ADC_MAX 4095.0
#define VOLTAGE_REF 3.3 // for uv sensor

// DHT20 sensor
DHT20 dht;
uint32_t lastTelemetryTime = 0;
Adafruit_seesaw ss;

// flag for if there was an error
int error = 0;

// ##### Function definitions begin here #####
float read_uv_sensor(int uv_pin, int samples = 10) {
  uint32_t sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(uv_pin);
    delayMicroseconds(100);
  }
  // divide by number of samples to compute avg
  return sum / (float)samples;
}

void send_sensor_data(float temperature, float humidity, int soil_moisture, float UVI) {
  DynamicJsonDocument doc(256);
    doc["temperature"] = temperature;
    doc["humidity"] = humidity;
    doc["soil_moisture"] = soil_moisture;
    doc["uv_level"] = UVI;

    char buffer[256];
    serializeJson(doc, buffer, sizeof(buffer));

    // HTTPS Send
    WiFiClientSecure client;
    client.setCACert(root_ca);

    HTTPClient http;
    http.begin(client, url);
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", SAS_TOKEN);

    int httpCode = http.POST(buffer);

    if (httpCode == 204) {
      Serial.print("Telemetry sent: ");
      Serial.println(buffer);
    } else {
      Serial.print("Failed to send. HTTP code: ");
      Serial.println(httpCode);
    }

    http.end();
}

float* get_sensor_data(DHT20& dht, Adafruit_seesaw& ss) {
  // GETTING TEMPERATURE AND HUMIDITY
  dht.read();

  float temperature = dht.getTemperature();
  float humidity = dht.getHumidity();

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("DHT20 sensor read error");
    return nullptr;
  }

  // convert temperature to farenheit
  temperature = (temperature * 9.0 / 5.0) + 32.0;
  
  if (!ss.touchRead(0)) {
    Serial.println("Soil moisture sensor read error");
    return nullptr;
  }
  
  // GETTING SOIL MOISTURE
  int soil_moisture = ss.touchRead(0);

  // Looked on ChatGPT to help with UV sensor calculations
  
  // GETTING UV INTENSITY (in UVI value)
  float raw_uv = read_uv_sensor(UV_SENSOR_PIN);
  // convert to voltage
  float voltage = (raw_uv / ADC_MAX) * VOLTAGE_REF;
  // remove offset
  float v_net = voltage - V_OFFSET;
  if (v_net < 0) {
    v_net = 0;
  }
  // uv intensity
  float uv_intensity = v_net / SENSITIVITY;
  float uv_intensity_Wm2 = uv_intensity * 10.0;
  // calculates the uv index value 0-11
  float UVI = uv_intensity_Wm2 * 40.0;

  float* params = new float[4]{temperature, humidity, (float)soil_moisture, UVI};
  return params;
}

void setup() {
  Serial.begin(9600);
  delay(500);

  // setup the mosfet pin
  pinMode(MOSFET_PIN, OUTPUT);
  digitalWrite(MOSFET_PIN, LOW);

  Wire.begin();
  dht.begin();
  while (!ss.begin(0x36)) {
    Serial.println("ERROR: Seesaw not found");
    delay(1000); // wait 1 second before retrying
  }

  Serial.println("Seesaw found!");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected");
  Serial.println(WiFi.localIP());
}

void loop() {
  float* params = get_sensor_data(dht, ss);
  if (params == nullptr) {
    return;
  }

  if (millis() - lastTelemetryTime >= TELEMETRY_INTERVAL) {

    send_sensor_data(params[0], params[1], (int)params[2], params[3]);
    lastTelemetryTime = millis();
  }

  // free allocated memory for params
  delete[] params;

  if ((int)params[2] < DRY_THRESHOLD) {
    // Soil moisture is low. Turning on the pump.
    digitalWrite(MOSFET_PIN, HIGH);
  }
  if ((int)params[2] > SATURATED_THRESHOLD) {
    // Soil is saturated. Turning off the pump.
    digitalWrite(MOSFET_PIN, LOW);
  }
}