/**************************************************************************
Math Trivia with Servo Timer
Fetch a random  trivia question from OpenTDB and display it on the LILYGO

- Left Button (GPIO 0): Guess TRUE
- Right Button (GPIO 35): Guess FALSE
- Servo Motor (GPIO 27): Starts at 90°, points to 0° (asnwer = True) or 180° (answer = False) 
- Automatically fetches a new question every 60 seconds (if user does not answer).   

Code built off Lab 5's provided code (HTTP Request Example) and Lab 4's servo_pwm_display
**************************************************************************/
#include "TFT_eSPI.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <Arduino_JSON.h>
#include <WiFiClientSecure.h>
#include <ESP32Servo.h>

// Update depending on the used wifi
const char* ssid = "Columbia University";
const char* password = "";

// ESP32 buttons
#define BUTTON_LEFT 0
#define BUTTON_RIGHT 35
// servo motor
#define PIN_SG90 27

// custom colours to match book cover
#define PINK 0xf091
#define GREEN 0x0563

volatile bool leftButtonPressed = false;
volatile bool rightButtonPressed = false;

TFT_eSPI tft = TFT_eSPI();
Servo servoTimer; // Create servo object

// Game state variables
String currentCorrectAnswer = "";  
bool questionActive = false;       
unsigned long lastFetchTime = 0;   
const unsigned long fetchInterval = 60000; // 1min

void setup() {
  Serial.begin(115200);
  delay(100);

  // setup our display
  tft.init();
  tft.setRotation(1);  // 1 = landscape, 2 = portrait
  tft.fillScreen(TFT_GOLD);

  Serial.print("display dimensions: ");
  Serial.print(tft.width());
  Serial.print(" x ");
  Serial.println(tft.height());

  // setup servo motor on pin 27
  ESP32PWM::allocateTimer(0);
  servoTimer.setPeriodHertz(50); // Standard 50Hz for SG90 servo
  servoTimer.attach(PIN_SG90, 500, 2400); // Attach with standard pulse widths
  servoTimer.write(90); // Start at center position

  // connect to wifi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }

  Serial.print("Connected to WiFi network with IP Address: ");
  Serial.println(WiFi.localIP());

  // setup our buttons
  pinMode(BUTTON_LEFT, INPUT_PULLUP);
  pinMode(BUTTON_RIGHT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTTON_LEFT), pressedLeftButton, FALLING);
  attachInterrupt(digitalPinToInterrupt(BUTTON_RIGHT), pressedRightButton, FALLING);

  // Fetch the first trivia question immediately on startup
  if (WiFi.status() == WL_CONNECTED) {
    fetchQuestion();
  } else {
    Serial.println("WiFi not connected");
  }
}

// Decode special chars from html encoding of API
String decodeHtml(String str) {
  str.replace("&#039;", "'");
  str.replace("&quot;", "\"");
  str.replace("&amp;", "&");
  str.replace("&lt;", "<");
  str.replace("&gt;", ">");
  str.replace("&deg;", "°");
  str.replace("&ocirc;", "ô");
  return str;
}

// Create wrap around text, w/o breaking words and adds indentation/margin
void drawIndentedText(TFT_eSPI &display, String text, int startX, int startY, int maxWidth, int indentX, int lineHeight) {
  int currentX = startX;
  int currentY = startY;
  
  int startIndex = 0;
  int spaceIndex = text.indexOf(' ');

  while (spaceIndex != -1) {
    String word = text.substring(startIndex, spaceIndex + 1);
    int wordWidth = display.textWidth(word);

    if (currentX + wordWidth > startX + maxWidth) {
      currentY += lineHeight;
      currentX = startX + indentX;
    }

    display.setCursor(currentX, currentY);
    display.print(word);

    currentX += wordWidth;
    startIndex = spaceIndex + 1;
    spaceIndex = text.indexOf(' ', startIndex);
  }

  if (startIndex < text.length()) {
    String lastWord = text.substring(startIndex);
    int wordWidth = display.textWidth(lastWord);

    if (currentX + wordWidth > startX + maxWidth) {
      currentY += lineHeight;
      currentX = startX + indentX;
    }

    display.setCursor(currentX, currentY);
    display.print(lastWord);
  }
}

void fetchQuestion() {
  questionActive = false; // Lock out inputs while fetching new data

  WiFiClientSecure secureClient;
  secureClient.setInsecure(); 

  HTTPClient http;
  String url = "https://opentdb.com/api.php?amount=1&category=19&type=boolean";

  http.begin(secureClient, url);
  int httpResponseCode = http.GET();

  if (httpResponseCode > 0) {
    String response = http.getString();
    JSONVar responseJSON = JSON.parse(response);

    if (JSON.typeof(responseJSON) == "undefined") {
      Serial.println("Parsing input failed!");
      questionActive = true; // Re-enable so it doesn't stay locked permanently
      return;
    }

    /* the output of API response
    
    Expected format: {"response_code":0,"results":[{"type":"boolean","difficulty":"medium","category":"Science: Mathematics",
    "question":"etcetc","correct_answer":"False","incorrect_answers":["True"]}]}% 
    */
    int responseCode = (int) responseJSON["response_code"];

    if (responseCode == 0) {
      // to check what is the raw response
      JSONVar results = responseJSON["results"];
      const char* rawQuestion = (const char*) results[0]["question"];
      const char* answer = (const char*) results[0]["correct_answer"];

      // format to mostly remove html issues 
      String question = decodeHtml(String(rawQuestion));
      currentCorrectAnswer = String(answer);

      // debugging prints 
      Serial.println(rawQuestion);
      Serial.println(question);
      Serial.println(answer);

      // Reset Servo to Center (unrevealed ans)
      servoTimer.write(90);

      // Update screen with new question
      tft.setTextSize(1);
      tft.fillScreen(TFT_GOLD);

      // Question text
      tft.setTextColor(PINK, TFT_GOLD);
      drawIndentedText(tft, question, 10, 35, 220, 15, 12);

      // Button prompt at the bottom
      tft.setCursor(10, 110);
      tft.setTextColor(TFT_BLACK, TFT_GOLD);
      tft.print("L: True   R: False");

      // Reset the timer and unlock the question everything is drawn
      lastFetchTime = millis();
      leftButtonPressed = false;  // clear button clicks during fetch response
      rightButtonPressed = false;
      questionActive = true;                        

    } else {
      Serial.println("API error response code.");
      questionActive = true;
    }
  } else {
    Serial.print("HTTP Error: ");
    Serial.println(httpResponseCode);
    questionActive = true;
  }
  http.end();
}

void pressedLeftButton() {
  leftButtonPressed = true;
}

void pressedRightButton() {
  rightButtonPressed = true;
}

void loop() {
  // Only process game logic if a valid question is currently active
  if (!questionActive) return;

  unsigned long elapsedTime = millis() - lastFetchTime;

  // Check if 1 minute has passed without an answer
  if (elapsedTime >= fetchInterval) {
    revealAnswer(false, "");
    delay(3000); // Pause to display answer 
    if (WiFi.status() == WL_CONNECTED) {
      fetchQuestion();
    }
    return;
  }

  // Left Button (user --> TRUE)
  if (leftButtonPressed) {
    leftButtonPressed = false;
    revealAnswer(true, "True");
    delay(3000); // Pause to show the result
    if (WiFi.status() == WL_CONNECTED) {
      fetchQuestion();
    }
    return;
  }

  // Right Button (user --> FALSE)
  if (rightButtonPressed) {
    rightButtonPressed = false;
    revealAnswer(true, "False");
    delay(3000); // Pause to show the result
    if (WiFi.status() == WL_CONNECTED) {
      fetchQuestion();
    }
    return;
  }
}

// Evaluate user guess, move the servo, and show result on screen
void revealAnswer(bool answeredByUser, String userGuess) {
  questionActive = false; // question is not answerable anymore

  // Move servo based on the actual API answer: 0° for True, 180° for False
  if (currentCorrectAnswer.equalsIgnoreCase("True")) {
    servoTimer.write(0);
  } else {
    servoTimer.write(180);
  }

  tft.fillRect(10, 95, 220, 35, TFT_GOLD); // Clear bottom prompt area
  tft.setCursor(10, 100);
  tft.setTextSize(2);

  if (answeredByUser) {
    bool isCorrect = userGuess.equalsIgnoreCase(currentCorrectAnswer);
    if (isCorrect) {
      tft.setTextColor(GREEN, TFT_GOLD);
      tft.println("CORRECT!");
    } else {
      tft.setTextColor(PINK, TFT_GOLD);
      tft.print("Ans: ");
      tft.println(currentCorrectAnswer);
    }
  } else {
    tft.setTextColor(PINK, TFT_GOLD);
    tft.print("Time! Ans: ");
    tft.println(currentCorrectAnswer);
  }
}