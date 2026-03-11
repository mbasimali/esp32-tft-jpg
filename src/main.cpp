#include <JPEGDecoder.h>
#include <TFT_eSPI.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>
#include <string.h>


// SD SPI Pins
#define SD_CS 10  // SD card chip select

TFT_eSPI tft = TFT_eSPI();  // Initialize TFT

constexpr uint8_t MAX_FILES = 10;
constexpr uint32_t IMAGE_INTERVAL_MS = 5000;

String fileList[MAX_FILES];
uint8_t fileCount = 0;
uint8_t currentFileIndex = 0;
uint32_t lastImageChange = 0;

void drawSdJpeg(const char *filename, int xpos, int ypos);
void jpegRender(int xpos, int ypos);
void showTime(uint32_t msTime);
void showCurrentImage();

void listFiles(fs::FS &fs, const char *dirname, uint8_t levels);

void setup() {
  Serial.begin(115200);

  // Wire.begin();

  // Initialize SPI explicitly
  SPI.begin(12, 13, 11, SD_CS);

  // Initialize TFT
  // pinMode(TFT_LED,OUTPUT);
  // digitalWrite(TFT_LED, HIGH);
  tft.begin();
  tft.setRotation(1); // Adjust rotation (1 = landscape)
  tft.fillScreen(TFT_BLACK);  
  tft.setTextSize(2);      // Set text size
    tft.setTextColor(TFT_WHITE);  // White text on blue background
    tft.setCursor(10, 20);
    tft.print("screen");
    Serial.println("printing on screen test");

  // Initialize SD card
  if (!SD.begin(SD_CS, SPI)) {
    Serial.println("Failed to initialize SD card!");
    tft.setTextColor(TFT_WHITE, TFT_RED);
    tft.setCursor(10, 50);
    tft.setTextSize(2);
    tft.print("SD Init Failed!");
    // while (1);
  }
  Serial.println("SD card initialized!");

  listFiles(SD, "/fruits", 0);

  if (fileCount == 0) {
    Serial.println("No image files found in /fruits");
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setCursor(10, 50);
    tft.setTextSize(2);
    tft.print("No files in /fruits");
    while (1);
  }

  showCurrentImage();
  currentFileIndex = (currentFileIndex + 1) % fileCount;
  lastImageChange = millis();
}

void loop() {
  if (fileCount == 0) {
    return;
  }

  if (millis() - lastImageChange >= IMAGE_INTERVAL_MS) {
    showCurrentImage();
    currentFileIndex = (currentFileIndex + 1) % fileCount;
    lastImageChange = millis();
  }
}


void showCurrentImage() {
  char imageFileName[30] = "/fruits/";
  strcat(imageFileName, fileList[currentFileIndex].c_str());
  drawSdJpeg(imageFileName, 0, 0);
}


void drawSdJpeg(const char *filename, int xpos, int ypos) {
 
  // Open the named file (the Jpeg decoder library will close it)
  File jpegFile = SD.open( filename, FILE_READ);  // or, file handle reference for SD library
 
  if ( !jpegFile ) {
    Serial.print("ERROR: File \""); 
    Serial.print(filename); 
    Serial.println ("\" not found!");
    tft.fillScreen(TFT_BLACK);
    return;
  }
 
  Serial.println("===========================");
  Serial.print("Drawing file: "); Serial.println(filename);
  Serial.println("===========================");
 
  // Use one of the following methods to initialise the decoder:
  // boolean decoded = JpegDec.decodeSdFile(jpegFile);  // Pass the SD file handle to the decoder,
  boolean decoded = JpegDec.decodeSdFile(filename);  // or pass the filename (String or character array)
 
  if (decoded) {
    // print information about the image to the serial port
    // jpegInfo();
    // render the image onto the screen at given coordinates
    jpegRender(xpos, ypos);
  }
  else {
    Serial.println("Jpeg file format not supported!");
  }
}

void jpegRender(int xpos, int ypos) {
 
  //jpegInfo(); // Print information from the JPEG file (could comment this line out)
 
  uint16_t *pImg;
  uint16_t mcu_w = JpegDec.MCUWidth;
  uint16_t mcu_h = JpegDec.MCUHeight;
  uint32_t max_x = JpegDec.width;
  uint32_t max_y = JpegDec.height;
 
  bool swapBytes = tft.getSwapBytes();
  tft.setSwapBytes(true);
  
  // Jpeg images are draw as a set of image block (tiles) called Minimum Coding Units (MCUs)
  // Typically these MCUs are 16x16 pixel blocks
  // Determine the width and height of the right and bottom edge image blocks
  // uint32_t min_w = min(mcu_w, max_x % mcu_w);
  // uint32_t min_h = min(mcu_h, max_y % mcu_h);
  uint32_t min_w = min((uint32_t)mcu_w, max_x % mcu_w);
  uint32_t min_h = min((uint32_t)mcu_h, max_y % mcu_h);

 
  // save the current image block size
  uint32_t win_w = mcu_w;
  uint32_t win_h = mcu_h;
 
  // record the current time so we can measure how long it takes to draw an image
  uint32_t drawTime = millis();
 
  // save the coordinate of the right and bottom edges to assist image cropping
  // to the screen size
  max_x += xpos;
  max_y += ypos;
 
  // Fetch data from the file, decode and display
  while (JpegDec.read()) {    // While there is more data in the file
    pImg = JpegDec.pImage ;   // Decode a MCU (Minimum Coding Unit, typically a 8x8 or 16x16 pixel block)
 
    // Calculate coordinates of top left corner of current MCU
    int mcu_x = JpegDec.MCUx * mcu_w + xpos;
    int mcu_y = JpegDec.MCUy * mcu_h + ypos;
 
    // check if the image block size needs to be changed for the right edge
    if (mcu_x + mcu_w <= max_x) win_w = mcu_w;
    else win_w = min_w;
 
    // check if the image block size needs to be changed for the bottom edge
    if (mcu_y + mcu_h <= max_y) win_h = mcu_h;
    else win_h = min_h;
 
    // copy pixels into a contiguous block
    if (win_w != mcu_w)
    {
      uint16_t *cImg;
      int p = 0;
      cImg = pImg + win_w;
      for (int h = 1; h < win_h; h++)
      {
        p += mcu_w;
        for (int w = 0; w < win_w; w++)
        {
          *cImg = *(pImg + w + p);
          cImg++;
        }
      }
    }
 
    // calculate how many pixels must be drawn
    uint32_t mcu_pixels = win_w * win_h;
 
    // draw image MCU block only if it will fit on the screen
    if (( mcu_x + win_w ) <= tft.width() && ( mcu_y + win_h ) <= tft.height())
      tft.pushImage(mcu_x, mcu_y, win_w, win_h, pImg);
    else if ( (mcu_y + win_h) >= tft.height())
      JpegDec.abort(); // Image has run off bottom of screen so abort decoding
  }
 
  tft.setSwapBytes(swapBytes);
 
  showTime(millis() - drawTime); // These lines are for sketch testing only
}


void showTime(uint32_t msTime) {
  Serial.print(F(" JPEG drawn in "));
  Serial.print(msTime);
  Serial.println(F(" ms "));
}

void listFiles(fs::FS &fs, const char *dirname, uint8_t levels) {
  File root = fs.open(dirname);
  if (!root) {
    Serial.println("Failed to open directory");
    return;
  }
  if (!root.isDirectory()) {
    Serial.println("Not a directory");
    return;
  }

  File file = root.openNextFile();
    while (file && fileCount < MAX_FILES) {
    if (!file.isDirectory()) {
      fileList[fileCount] = file.name(); // Store file name in the array
      Serial.print("Added file: "); // Print each file as it's added
      Serial.println(fileList[fileCount]);
      fileCount++;
    }
    file = root.openNextFile();
  }
}