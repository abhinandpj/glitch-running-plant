#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <FS.h>
#include <Wire.h>
#include <U8g2lib.h>          // Install "U8g2" by olikraus in Library Manager
#include <driver/i2s.h>
#include <string.h>

// =================================================
// 1. L298N MOTOR DRIVER
// =================================================

#define IN1 13
#define IN2 14
#define IN3 25
#define IN4 26

// ENA and ENB jumpers installed

// =================================================
// 2. FOUR ULTRASONIC SENSORS
// =================================================
// NOTE: FRONT_ECHO and LEFT_ECHO were MOVED to GPIO 36 and 39
// to free GPIO 17 and 19 for the OLED display.

#define FRONT_TRIG 16
#define FRONT_ECHO 36      // was 17

#define LEFT_TRIG 18
#define LEFT_ECHO 39       // was 19

#define RIGHT_TRIG 21
#define RIGHT_ECHO 22

#define BACK_TRIG 32
#define BACK_ECHO 33

#define DETECTION_DISTANCE 25      // used for sound/mood triggers

// Avoid distances: the bot starts turning BEFORE reaching these.
// Increase them if it still bumps into things.
#define FRONT_AVOID_DISTANCE 45
#define SIDE_AVOID_DISTANCE  30

#define SENSOR_GAP_MS 30

// =================================================
// 2B. RAIN SENSOR
// =================================================

#define RAIN_PIN 34             // DO pin of rain module (input-only pin)
#define RAIN_ACTIVE_LEVEL LOW   // most modules pull DO LOW when wet

#define FLEE_TIME_MS 2500       // how long it runs away after water

// =================================================
// 2C. OLED DISPLAY (I2C)
// =================================================
// OLED SCL -> GPIO 17, SDA -> GPIO 19, VCC -> 3.3V, GND -> GND
// Using SH1106. If your screen is SSD1306, change the constructor below to:
// U8G2_SSD1306_128X64_NONAME_F_HW_I2C

#define OLED_SCL 17
#define OLED_SDA 19

U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(
  U8G2_R0,
  U8X8_PIN_NONE,
  OLED_SCL,
  OLED_SDA
);

#define LEFT_EYE_X  36
#define RIGHT_EYE_X 92

enum Mood {
  MOOD_CALM,
  MOOD_ANGRY,
  MOOD_SCARED,
  MOOD_SAD
};

Mood mood = MOOD_CALM;
unsigned long moodUntil = 0;

// =================================================
// 3. SD CARD
// =================================================

#define SD_CS   5
#define SD_SCK  23
#define SD_MISO 4
#define SD_MOSI 15

#define SD_FREQUENCY 4000000

// =================================================
// 4. MAX98357A SPEAKER
// =================================================

#define I2S_BCLK 27
#define I2S_LRC  2
#define I2S_DOUT 12

#define I2S_PORT I2S_NUM_0

#define AUDIO_BUFFER_SIZE 1024

// VOLUME: 1.0 = original, 2.0 = double, 3.0 = triple, etc.
// Too high causes distortion (clipping). Try 2.0 to 4.0.
#define VOLUME_GAIN 3.0f

// Extra loud volume only for the rain sound (nigeshhh.wav).
// 8.0 = very loud. Lower it (5.0 to 6.0) if it sounds crackly.
#define WATER_VOLUME_GAIN 8.0f

// =================================================
// 5. AUDIO FILES
// =================================================

const char* START_AUDIO   = "/DCIM/ipotheram.wav";
const char* GENERAL_AUDIO = "/DCIM/sayip.wav";
const char* DRY_AUDIO     = "/DCIM/thanuur.wav";
const char* OBJECT_AUDIO  = "/DCIM/vellam.wav";
const char* WATER_AUDIO   = "/DCIM/nigeshhh.wav";   // played when rain is detected

// =================================================
// 6. WAV INFORMATION
// =================================================

struct WAVInfo {
  uint16_t audioFormat;
  uint16_t channels;
  uint32_t sampleRate;
  uint16_t bitsPerSample;
  uint16_t blockAlign;
  uint32_t dataSize;
  uint32_t dataPosition;
};

alignas(4) uint8_t audioBuffer[AUDIO_BUFFER_SIZE];

bool sdReady = false;
bool i2sInstalled = false;

// AUDIO RUNS IN ITS OWN TASK (CORE 0) SO MOTORS KEEP MOVING WHILE IT TALKS
QueueHandle_t audioQueue;
volatile bool audioBusy = false;

unsigned long lastDetectionTime = 0;
unsigned long lastRainTime = 0;

const unsigned long AUDIO_COOLDOWN = 3000;
const unsigned long RAIN_COOLDOWN  = 5000;

// =================================================
// 7. MOTOR FUNCTIONS
// =================================================

void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void moveForward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void moveBackward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void turnLeft() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnRight() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

// =================================================
// 8. ULTRASONIC DISTANCE
// =================================================

float getDistance(int trigPin, int echoPin) {

  digitalWrite(trigPin, LOW);
  delayMicroseconds(3);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, 25000);

  if (duration == 0) return 400;

  return duration * 0.0343 / 2.0;
}

void readSensors(float &front, float &left, float &right, float &back) {

  front = getDistance(FRONT_TRIG, FRONT_ECHO);
  delay(SENSOR_GAP_MS);

  left = getDistance(LEFT_TRIG, LEFT_ECHO);
  delay(SENSOR_GAP_MS);

  right = getDistance(RIGHT_TRIG, RIGHT_ECHO);
  delay(SENSOR_GAP_MS);

  back = getDistance(BACK_TRIG, BACK_ECHO);
  delay(SENSOR_GAP_MS);
}

// =================================================
// 9. READ EXACT BYTES
// =================================================

bool readExact(File &file, uint8_t* buffer, size_t length) {

  size_t received = 0;

  while (received < length) {

    int count = file.read(buffer + received, length - received);

    if (count <= 0) return false;

    received += count;
  }

  return true;
}

// =================================================
// 10. LITTLE ENDIAN
// =================================================

uint16_t read16(File &file) {

  uint8_t b[2];

  if (!readExact(file, b, 2)) return 0;

  return (uint16_t)b[0] | ((uint16_t)b[1] << 8);
}

uint32_t read32(File &file) {

  uint8_t b[4];

  if (!readExact(file, b, 4)) return 0;

  return (uint32_t)b[0] |
         ((uint32_t)b[1] << 8) |
         ((uint32_t)b[2] << 16) |
         ((uint32_t)b[3] << 24);
}

// =================================================
// 11. READ WAV HEADER
// =================================================

bool readWAVHeader(File &file, WAVInfo &wav) {

  if (!file.seek(0)) return false;

  char riff[4], wave[4];

  if (!readExact(file, (uint8_t*)riff, 4))
    return false;

  read32(file);

  if (!readExact(file, (uint8_t*)wave, 4))
    return false;

  if (
    memcmp(riff, "RIFF", 4) != 0 ||
    memcmp(wave, "WAVE", 4) != 0
  ) return false;

  bool fmtFound = false;
  bool dataFound = false;

  while (file.position() + 8 <= file.size()) {

    char chunkID[4];

    if (!readExact(file, (uint8_t*)chunkID, 4))
      return false;

    uint32_t chunkSize = read32(file);
    uint32_t chunkStart = file.position();

    if (chunkSize > file.size() - chunkStart)
      return false;

    if (memcmp(chunkID, "fmt ", 4) == 0) {

      if (chunkSize < 16) return false;

      wav.audioFormat = read16(file);
      wav.channels = read16(file);
      wav.sampleRate = read32(file);

      read32(file);

      wav.blockAlign = read16(file);
      wav.bitsPerSample = read16(file);

      fmtFound = true;
    }

    else if (memcmp(chunkID, "data", 4) == 0) {

      wav.dataPosition = chunkStart;
      wav.dataSize = chunkSize;

      dataFound = true;
      break;
    }

    uint32_t nextChunk = chunkStart + chunkSize + (chunkSize & 1);

    if (nextChunk > file.size()) return false;

    if (!file.seek(nextChunk)) return false;
  }

  if (!fmtFound || !dataFound) return false;

  if (
    wav.audioFormat != 1 ||
    wav.bitsPerSample != 16 ||
    (wav.channels != 1 && wav.channels != 2) ||
    wav.sampleRate < 8000 ||
    wav.sampleRate > 96000 ||
    wav.blockAlign != wav.channels * 2 ||
    wav.dataPosition > file.size() ||
    wav.dataSize > file.size() - wav.dataPosition ||
    wav.dataSize % wav.blockAlign != 0
  ) return false;

  return file.seek(wav.dataPosition);
}

// =================================================
// 12. STOP I2S
// =================================================

void stopI2S() {

  if (i2sInstalled) {

    i2s_zero_dma_buffer(I2S_PORT);

    i2s_driver_uninstall(I2S_PORT);

    i2sInstalled = false;
  }
}

// =================================================
// 13. SETUP I2S
// =================================================

bool setupI2S(uint32_t sampleRate, uint16_t channels) {

  i2s_config_t config = {};

  config.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);

  config.sample_rate = sampleRate;

  config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;

  config.channel_format =
    channels == 1
      ? I2S_CHANNEL_FMT_ONLY_LEFT
      : I2S_CHANNEL_FMT_RIGHT_LEFT;

  config.communication_format = I2S_COMM_FORMAT_STAND_I2S;

  config.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;

  config.dma_buf_count = 16;
  config.dma_buf_len = 512;

  config.use_apll = false;
  config.tx_desc_auto_clear = true;

  esp_err_t result = i2s_driver_install(I2S_PORT, &config, 0, NULL);

  if (result != ESP_OK) return false;

  i2sInstalled = true;

  i2s_pin_config_t pins = {};

  pins.bck_io_num = I2S_BCLK;
  pins.ws_io_num = I2S_LRC;
  pins.data_out_num = I2S_DOUT;
  pins.data_in_num = I2S_PIN_NO_CHANGE;

  if (i2s_set_pin(I2S_PORT, &pins) != ESP_OK) {
    stopI2S();
    return false;
  }

  if (i2s_set_clk(
        I2S_PORT,
        sampleRate,
        I2S_BITS_PER_SAMPLE_16BIT,
        channels == 1 ? I2S_CHANNEL_MONO : I2S_CHANNEL_STEREO
      ) != ESP_OK) {
    stopI2S();
    return false;
  }

  i2s_zero_dma_buffer(I2S_PORT);

  return true;
}

// =================================================
// 14. PLAY AUDIO (RUNS INSIDE THE AUDIO TASK)
// =================================================
// NOTE: this no longer stops the motors, so the bot keeps moving.

void playAudioNow(const char* filename) {

  if (!sdReady) return;

  Serial.println();
  Serial.print("PLAYING: ");
  Serial.println(filename);

  if (!SD.exists(filename)) {
    Serial.println("AUDIO FILE NOT FOUND");
    return;
  }

  File file = SD.open(filename, FILE_READ);

  if (!file) return;

  WAVInfo wav = {};

  if (!readWAVHeader(file, wav)) {

    Serial.println("WAV HEADER ERROR");

    file.close();
    return;
  }

  if (!setupI2S(wav.sampleRate, wav.channels)) {

    Serial.println("I2S SETUP FAILED");

    file.close();
    return;
  }

  // PICK VOLUME: rain sound is louder than the others
  float gain = (filename == WATER_AUDIO) ? WATER_VOLUME_GAIN : VOLUME_GAIN;

  uint32_t remaining = wav.dataSize;

  uint16_t carry = 0;

  bool error = false;

  while (remaining > 0) {

    uint32_t position = file.position();

    uint32_t sectorRemaining = 512 - (position % 512);

    size_t bufferSpace = AUDIO_BUFFER_SIZE - carry;

    size_t bytesToRead = remaining;

    if (bytesToRead > sectorRemaining)
      bytesToRead = sectorRemaining;

    if (bytesToRead > bufferSpace)
      bytesToRead = bufferSpace;

    size_t bytesRead = file.read(audioBuffer + carry, bytesToRead);

    if (bytesRead == 0) {
      error = true;
      break;
    }

    remaining -= bytesRead;

    size_t availableBytes = carry + bytesRead;

    size_t bytesToWrite = availableBytes - (availableBytes % wav.blockAlign);

    if (bytesToWrite > 0) {

      // APPLY VOLUME GAIN WITH CLIPPING

      int16_t* samples = (int16_t*)audioBuffer;
      size_t sampleCount = bytesToWrite / 2;

      for (size_t i = 0; i < sampleCount; i++) {

        int32_t value = (int32_t)(samples[i] * gain);

        if (value > 32767) value = 32767;
        if (value < -32768) value = -32768;

        samples[i] = (int16_t)value;
      }

      size_t offset = 0;

      while (offset < bytesToWrite) {

        size_t written = 0;

        esp_err_t result = i2s_write(
          I2S_PORT,
          audioBuffer + offset,
          bytesToWrite - offset,
          &written,
          portMAX_DELAY
        );

        if (result != ESP_OK || written == 0) {
          error = true;
          break;
        }

        offset += written;
      }
    }

    if (error) break;

    carry = availableBytes - bytesToWrite;

    if (carry > 0) {
      memmove(audioBuffer, audioBuffer + bytesToWrite, carry);
    }

    yield();
  }

  if (carry != 0) error = true;

  file.close();

  delay(200);

  stopI2S();

  if (!error)
    Serial.println("AUDIO COMPLETE");
  else
    Serial.println("AUDIO ERROR");
}

// =================================================
// 14B. AUDIO TASK + REQUEST FUNCTION
// =================================================

void audioTask(void* parameter) {

  const char* filename;

  for (;;) {

    if (xQueueReceive(audioQueue, &filename, portMAX_DELAY) == pdTRUE) {

      playAudioNow(filename);

      audioBusy = false;
    }
  }
}

// Returns true if the audio was accepted, false if one is already playing
bool requestAudio(const char* filename) {

  if (!sdReady || audioBusy) return false;

  audioBusy = true;

  if (xQueueSend(audioQueue, &filename, 0) != pdTRUE) {
    audioBusy = false;
    return false;
  }

  return true;
}

// =================================================
// 15. OLED EYES
// =================================================

void setMood(Mood newMood, unsigned long holdMs) {
  mood = newMood;
  moodUntil = millis() + holdMs;
}

void drawEye(int x, bool rightEye, bool blinking) {

  switch (mood) {

    case MOOD_CALM:

      if (blinking) {
        u8g2.drawRBox(x - 18, 30, 36, 5, 2);
      }
      else {
        u8g2.drawRBox(x - 18, 16, 36, 32, 10);

        u8g2.setDrawColor(0);
        u8g2.drawDisc(x, 34, 7);
        u8g2.setDrawColor(1);
      }
      break;

    case MOOD_ANGRY:

      u8g2.drawRBox(x - 18, 16, 36, 32, 10);

      u8g2.setDrawColor(0);

      if (!rightEye)
        u8g2.drawTriangle(x - 20, 12, x + 20, 12, x + 20, 32);
      else
        u8g2.drawTriangle(x - 20, 12, x + 20, 12, x - 20, 32);

      u8g2.setDrawColor(1);
      break;

    case MOOD_SCARED:

      u8g2.drawCircle(x, 32, 20);

      // shaky tiny pupil
      u8g2.drawDisc(x + random(-3, 4), 32 + random(-3, 4), 4);
      break;

    case MOOD_SAD:

      u8g2.drawRBox(x - 18, 16, 36, 32, 10);

      u8g2.setDrawColor(0);

      if (!rightEye)
        u8g2.drawTriangle(x - 20, 12, x + 2, 12, x - 20, 30);
      else
        u8g2.drawTriangle(x + 20, 12, x - 2, 12, x + 20, 30);

      u8g2.setDrawColor(1);

      // tear
      u8g2.drawDisc(x, 56, 3);
      break;
  }
}

void updateEyes() {

  if (mood != MOOD_CALM && millis() > moodUntil) {
    mood = MOOD_CALM;
  }

  bool blinking = (millis() % 3500) < 150;

  u8g2.clearBuffer();

  drawEye(LEFT_EYE_X, false, blinking);
  drawEye(RIGHT_EYE_X, true, blinking);

  // sweat drop when scared
  if (mood == MOOD_SCARED) {
    u8g2.drawDisc(120, 14, 3);
    u8g2.drawTriangle(120, 5, 117, 12, 123, 12);
  }

  u8g2.sendBuffer();
}

// =================================================
// 16. ROBOT MOVEMENT
// =================================================

void robotMovement(
  float front,
  float left,
  float right,
  float back
) {

  // FRONT OBSTACLE

  if (front <= FRONT_AVOID_DISTANCE) {

    Serial.println("FRONT OBSTACLE");

    stopMotors();
    delay(200);

    // REVERSE IF BACK IS CLEAR

    if (back > SIDE_AVOID_DISTANCE + 5) {

      Serial.println("REVERSING");

      moveBackward();
      delay(350);

      stopMotors();
      delay(150);
    }

    // TURN TOWARDS MORE OPEN SPACE

    if (left > right && left > SIDE_AVOID_DISTANCE) {

      Serial.println("TURN LEFT");

      turnLeft();
      delay(450);
    }

    else if (right > SIDE_AVOID_DISTANCE) {

      Serial.println("TURN RIGHT");

      turnRight();
      delay(450);
    }

    else {

      Serial.println("NO SPACE TO TURN");

      stopMotors();
      return;
    }

    stopMotors();
    delay(100);
  }

  // LEFT OBSTACLE

  else if (left <= SIDE_AVOID_DISTANCE) {

    Serial.println("LEFT OBSTACLE");

    turnRight();
    delay(300);

    stopMotors();
  }

  // RIGHT OBSTACLE

  else if (right <= SIDE_AVOID_DISTANCE) {

    Serial.println("RIGHT OBSTACLE");

    turnLeft();
    delay(300);

    stopMotors();
  }

  // CLEAR PATH

  else {

    moveForward();
  }
}

// =================================================
// 17. FLEE FROM WATER
// =================================================
// Runs away (while avoiding obstacles) for FLEE_TIME_MS.
// The water sound keeps playing in the audio task meanwhile.

void flee() {

  Serial.println("FLEEING!");

  setMood(MOOD_SCARED, FLEE_TIME_MS + 500);

  unsigned long start = millis();

  while (millis() - start < FLEE_TIME_MS) {

    float front, left, right, back;

    readSensors(front, left, right, back);

    robotMovement(front, left, right, back);

    updateEyes();
  }

  stopMotors();
}

// =================================================
// 18. SETUP
// =================================================

void setup() {

  Serial.begin(115200);

  delay(1000);

  Serial.println("==========================");
  Serial.println("PLANT ROBOT STARTING");
  Serial.println("==========================");

  // MOTOR INITIALIZATION

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  stopMotors();

  // ULTRASONIC INITIALIZATION

  pinMode(FRONT_TRIG, OUTPUT);
  pinMode(FRONT_ECHO, INPUT);

  pinMode(LEFT_TRIG, OUTPUT);
  pinMode(LEFT_ECHO, INPUT);

  pinMode(RIGHT_TRIG, OUTPUT);
  pinMode(RIGHT_ECHO, INPUT);

  pinMode(BACK_TRIG, OUTPUT);
  pinMode(BACK_ECHO, INPUT);

  digitalWrite(FRONT_TRIG, LOW);
  digitalWrite(LEFT_TRIG, LOW);
  digitalWrite(RIGHT_TRIG, LOW);
  digitalWrite(BACK_TRIG, LOW);

  // RAIN SENSOR INITIALIZATION

  pinMode(RAIN_PIN, INPUT);

  // OLED INITIALIZATION

  u8g2.begin();
  u8g2.setBusClock(400000);

  updateEyes();

  // SD CARD INITIALIZATION

  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);

  if (SD.begin(SD_CS, SPI, SD_FREQUENCY)) {

    sdReady = true;

    Serial.println("SD CARD READY");
  }

  else {

    Serial.println("SD CARD ERROR");
  }

  if (sdReady && !SD.exists("/DCIM")) {

    Serial.println("DCIM FOLDER NOT FOUND");

    sdReady = false;
  }

  // START AUDIO TASK ON CORE 0 (loop() runs on core 1)

  audioQueue = xQueueCreate(1, sizeof(const char*));

  xTaskCreatePinnedToCore(
    audioTask,
    "audioTask",
    8192,
    NULL,
    2,
    NULL,
    0
  );

  Serial.println("ROBOT READY");

  // STARTUP AUDIO (wait until it finishes before moving)

  if (sdReady) {

    requestAudio(START_AUDIO);

    while (audioBusy) {
      updateEyes();
      delay(50);
    }
  }
}

// =================================================
// 19. MAIN LOOP
// =================================================

void loop() {

  // READ FOUR SENSORS

  float front, left, right, back;

  readSensors(front, left, right, back);

  // READ RAIN SENSOR

  bool rainDetected = (digitalRead(RAIN_PIN) == RAIN_ACTIVE_LEVEL);

  // PRINT DISTANCES

  Serial.println("------------------------");

  Serial.print("FRONT: ");
  Serial.println(front);

  Serial.print("LEFT: ");
  Serial.println(left);

  Serial.print("RIGHT: ");
  Serial.println(right);

  Serial.print("BACK: ");
  Serial.println(back);

  Serial.print("RAIN: ");
  Serial.println(rainDetected ? "WET" : "DRY");

  // DETECT OBJECT FROM ANY SENSOR

  bool objectDetected =
    front <= DETECTION_DISTANCE ||
    left <= DETECTION_DISTANCE ||
    right <= DETECTION_DISTANCE ||
    back <= DETECTION_DISTANCE;

  // ALL FOUR SENSORS DETECT SOMETHING AT THE SAME TIME

  bool allDetected =
    front <= DETECTION_DISTANCE &&
    left <= DETECTION_DISTANCE &&
    right <= DETECTION_DISTANCE &&
    back <= DETECTION_DISTANCE;

  unsigned long now = millis();

  // PRIORITY: RAIN > ALL 4 SENSORS > SINGLE OBSTACLE

  if (rainDetected && now - lastRainTime >= RAIN_COOLDOWN) {

    Serial.println("RAIN DETECTED");

    requestAudio(WATER_AUDIO);

    flee();                       // run away while the sound plays

    lastRainTime = millis();
    lastDetectionTime = millis(); // avoids obstacle sound right after

    updateEyes();
    return;
  }

  else if (allDetected) {

    setMood(MOOD_SAD, 2000);      // cornered

    if (now - lastDetectionTime >= AUDIO_COOLDOWN) {

      Serial.println("ALL 4 SENSORS DETECTED");

      if (requestAudio(DRY_AUDIO)) {
        lastDetectionTime = now;
      }
    }
  }

  else if (objectDetected) {

    setMood(MOOD_ANGRY, 1200);

    if (now - lastDetectionTime >= AUDIO_COOLDOWN) {

      Serial.println("OBJECT DETECTED");

      if (requestAudio(GENERAL_AUDIO)) {
        lastDetectionTime = now;
      }
    }
  }

  // CONTROL MOTORS

  robotMovement(front, left, right, back);

  // UPDATE OLED EYES

  updateEyes();
}
