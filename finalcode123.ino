#include <Arduino.h>
#include <DHT.h>                  // Library for DHT sensors
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>    // Library for OLED

const int tecControlPin = 18;    // GPIO pin connected to relay module control input for TEC
const int fanControlPin = 19;    // GPIO pin connected to relay module control input for fan
const int irSensorPin = 12;      // Pin for Box Open/Close sensor
const int shockSensorPin = 4;   // Change shock sensor pin to GPIO 4

// The rest of your code remains the same...   // Pin for Shock Sensor (801S)
const int buzzerPin = 15;        // Pin for Buzzer
#define DHTPIN 5                 // Pin connected to DHT sensor data pin (DHT11)
#define DHTTYPE DHT11            // DHT type is DHT11

const float desiredTemperatureMin = 10.0;  // Desired minimum temperature (°C)
const float desiredTemperatureMax = 20.0;  // Desired maximum temperature (°C)

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1         // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C      // I2C address for the OLED display

// Initialize the OLED display using I2C (SDA, SCL pins)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Initialize DHT sensor
DHT dht(DHTPIN, DHTTYPE);

// Fixed battery percentage
const int fixedBatteryPercentage = 50;

void setup() {
  Serial.begin(115200);

  pinMode(tecControlPin, OUTPUT);   // Initialize relay module control pin as output for TEC
  pinMode(fanControlPin, OUTPUT);   // Initialize relay module control pin as output for fan
  pinMode(irSensorPin, INPUT);      // Initialize Box Open/Close sensor pin as input
  pinMode(shockSensorPin, INPUT);   // Initialize shock sensor pin as input
  pinMode(buzzerPin, OUTPUT);       // Initialize buzzer pin as output

  // Initialize OLED display with dimensions
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;); // Don't proceed, loop forever
  }
  display.display();
  delay(2000);  // Pause for 2 seconds

  // Clear the buffer
  display.clearDisplay();
  display.display();

  // Initialize DHT sensor
  dht.begin();
}

void loop() {
  // Read temperature and humidity from DHT sensor
  float currentTemperature = dht.readTemperature();  // Read temperature
  float currentHumidity = dht.readHumidity();        // Read humidity

  // Check if temperature and humidity readings are valid (NaN = not a number)
  if (isnan(currentTemperature) || isnan(currentHumidity)) {
    Serial.println("Failed to read from DHT sensor!");
    delay(2000);
    return;
  }

  // Read Box Open/Close sensor (Reversed logic: 0 = closed, 1 = open)
  bool isBoxClosed = !digitalRead(irSensorPin);

  // Read shock sensor (1 = vibration detected, 0 = no vibration)
  bool isVibrationDetected = digitalRead(shockSensorPin);

  // Control fan based on box open/close status
  bool isFanOn = !isBoxClosed; // Fan ON when box is open, OFF when box is closed
  digitalWrite(fanControlPin, isFanOn ? HIGH : LOW);

  // Buzzer logic
  if (!isBoxClosed) {
    digitalWrite(buzzerPin, HIGH);
    delay(5000);
    digitalWrite(buzzerPin, LOW);
  } else if (isVibrationDetected) {
    digitalWrite(buzzerPin, HIGH);
    delay(3000);
    digitalWrite(buzzerPin, LOW);
  }

  // Update OLED with temperature, humidity, and fixed battery percentage
  display.clearDisplay();  // Clear display for fresh update
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("Temp: ");
  display.print(currentTemperature);
  display.println(" C");
  display.print("Hum: ");
  display.print(currentHumidity);
  display.println(" %");

  // Display Box Open/Close sensor status
  display.setCursor(0, 30);  // Position for Box status
  display.print("Box: ");
  if (isBoxClosed) {
    display.println("Closed");
  } else {
    display.println("Open");
  }

  // Display shock sensor status
  display.setCursor(0, 40);  // Position for shock sensor status
  if (isVibrationDetected) {
    display.println("Shock: Detected");
    Serial.println("Shock detected!");
  } else {
    display.println("Shock: None");
    Serial.println("No shock detected.");
  }

  // Display Fan status
  display.setCursor(0, 50);  // Position for fan status
  display.print("Fan: ");
  if (isFanOn) {
    display.println("ON");
  } else {
    display.println("OFF");
  }

  // Display fixed battery percentage
  display.setCursor(70, 50);  // Position for battery percentage
  display.print("Batt: ");
  display.print(fixedBatteryPercentage);
  display.println("%");

  display.display();
  delay(2000);
}
