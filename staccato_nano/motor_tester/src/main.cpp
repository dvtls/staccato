#include <TMCStepper.h>         // TMCstepper - https://github.com/teemuatlut/TMCStepper
#include <SoftwareSerial.h>     // Software serial for the UART to TMC2209 - https://www.arduino.cc/en/Reference/softwareSerial
#include <Streaming.h>          // For serial debugging output - https://www.arduino.cc/reference/en/libraries/streaming/

#define EN_PIN           8      // Enable - BROWN
#define DIR_PIN          10      // Direction - YELLOW
#define STEP_PIN         9      // Step - ORANGE
#define SW_SCK           3      // Software Slave Clock (SCK) - BLUE
#define SW_TX            12      // SoftwareSerial receive pin - GREEN
#define SW_RX            11      // SoftwareSerial transmit pin - PURPLE
#define DRIVER_ADDRESS   0b00   // TMC2209 Driver address according to MS1 and MS2
#define R_SENSE 0.11f           // SilentStepStick series use 0.11 ...and so does my fysetc TMC2209 (?)

SoftwareSerial SoftSerial(SW_RX, SW_TX);
TMC2209Stepper driver(&SoftSerial, 0.11f, 0b00);

void setup() {
  Serial.begin(115200);
  SoftSerial.begin(19200);
  driver.begin();
}

void loop() {
  auto version = driver.version();
  if (version != 0x21) {
    Serial.print(version); 
    Serial.println("Driver communication issue");
  }
}
