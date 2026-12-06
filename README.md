# coms3930-module-4
GitHub Repo for Module 4 - Tangible Notification System
The goal for Module 4 was to connect to a web service to retrieve information and make it tangible using a servo motor connected to the ESP32, in conjunction with the built-in-display of the microcontroller. Additionally, a new feature of this module is the usage of 3D printing; employed to create a custom servo horn and enclosure for the project. The final design chosen was inspired by the book I’m currently reading, The Housekeeper and the Professor by Yoko Ogawa and aims to bring some amusement/joy through math as in the story.

<img width="500" height="500" alt="mo4_device_gif" src="https://github.com/user-attachments/assets/f2ee7410-31e6-4c18-841d-c0d4241637b0" />

# Components
For hardware and fabrication:
- ESP32
- Servo Motor (SG90) - connected to PIN27
- Jumper Wires - connect servo motor and ESP32 (search your component pinout)
- 3D printed servo motor horn and enclosure
+ connection to a computer/Arduino IDE through USB-C cable. 

The software relies on Arduino IDE to fetch information from the Math Trivia API (https://opentdb.com/api.php?amount=1&category=19&type=boolean) and communicate with the built-in-display and the servo motor. 

# Code - Design Choices
To change the design interface, mostly look for the use of '''tft.fillScreen''' and '''tft.setTextColor'''. For this project, I wanted to follow the colour pallete of the edition I own, so I decided to not only rely on the tft color library and have custom colours defined by macros in the beginning of the program:
```c++
#define PINK 0xf091
#define GREEN 0x0563
```
To change the game functionality: 
* ```const unsigned long fetchInterval = 60000;``` : change the interval between GETs when user is inactive (1min);
* ```String url = "https://opentdb.com/api.php?amount=1&category=19&type=boolean";``` : determine the Web API used for the program;

The following code snippet is responsible for controlling the servo motor. It starts from the middle position, such that the servo motor's square root form is positioned as written. 
```c++
  // setup servo motor on pin 27
  ESP32PWM::allocateTimer(0);
  servoTimer.setPeriodHertz(50); // Standard 50Hz for SG90 servo
  servoTimer.attach(PIN_SG90, 500, 2400); // Attach with standard pulse widths
  servoTimer.write(90);
```
I chose to have it move to the left (up when in the stand) for when the actual answer (supplied by the API) was TRUE and to the right (down when in the stand) for FALSE. Since the display already informs the user about their guess in relation to the expectation, I wanted it to be an alternative visualisation of the actual answer. 
```c++
if (currentCorrectAnswer.equalsIgnoreCase("True")) {
    servoTimer.write(0);
  } else {
    servoTimer.write(180);
  }
```
A suggestion from the showcase and that I hadn't noticied before is to update the orientations written from horizontal (left/right) to vertical (up/down) to better suit how it looks when in the stand. So that is something that can be further explored. 

<img width="4096" height="3072" alt="mod4_gallery" src="https://github.com/user-attachments/assets/2ac00d10-938d-4cd7-8e87-be45347d93db" />

