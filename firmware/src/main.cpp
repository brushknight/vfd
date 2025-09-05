#include <Arduino.h>
#include <U8g2lib.h>

#ifdef U8X8_HAVE_HW_SPI
#include <SPI.h>
#endif

// ===== GP1294AI VFD Configuration =====
#define VFD_CLK    4    // Clock pin (SCK)
#define VFD_DATA   15   // Data pin (MOSI) 
#define VFD_CS     17   // Chip Select pin
#define VFD_RESET  5    // Reset pin

// Use U8G2 for pixel-level graphics
U8G2_GP1294AI_256X48_F_4W_SW_SPI u8g2(
  U8G2_R0,
  /* clock=*/ VFD_CLK, 
  /* data=*/  VFD_DATA, 
  /* cs=*/    VFD_CS, 
  /* dc=*/    U8X8_PIN_NONE,
  /* reset=*/ VFD_RESET
);

// Display dimensions
#define DISPLAY_WIDTH 256
#define DISPLAY_HEIGHT 48

// Startup animation parameters
int linePosition = 0;              // Start position (depends on direction)
int lineWidth = 2;                 // Width/height of the scanning line
float velocity = 0.0;              // Current velocity (can be negative)
bool startupComplete = false;
int moveDirection = 1;             // 1=top-to-bottom, 2=left-to-right, 3=bottom-to-top, 4=right-to-left
bool bouncingBack = false;         // Track if we're in the bounce-back phase
bool atWall = false;               // Track if we're paused at wall
int wallPauseFrames = 0;           // Frames to pause at wall

// Basketball physics parameters
float gravity = 0.12;              // Constant acceleration coefficient
float bounceEnergyLoss = 0.0;      // Perfect ball - no energy lost on bounce
float maxVelocity = 3.0;           // Terminal velocity limit
int wallPauseDuration = 1;         // Almost instant bounce (1 frame = ~16ms pause)

unsigned long lastFrame = 0;
const unsigned long FRAME_DELAY = 16; // 60+ FPS for smooth animation

// Random character display parameters
bool showRandomChars = false;          // Toggle between animation and random chars
                                      // Set to 'true' to start immediately with random characters
unsigned long lastRandomUpdate = 0;
const unsigned long RANDOM_REFRESH_DELAY = 100; // 10 times per second (1000ms / 10 = 100ms)

// Moving window parameters
const int RANDOM_STRING_LENGTH = 1000;
char randomStringBuffer[RANDOM_STRING_LENGTH + 1]; // +1 for null terminator
int windowPosition = 0;               // Current position in the buffer
bool bufferInitialized = false;      // Flag to track if buffer is generated

// Character sets for random display
const char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
const char digits[] = "0123456789";
const char symbols[] = "!@#$%^&*()_+-=[]{}|;:,.<>?/~`";
const char empty[] = " ";  // Empty space character

// Easter egg messages
const char* easterEggs[] = {
    "SECTION 9",             // Ghost in the Shell
    "NERV",                  // Evangelion
    "GHOST IN THE SHELL",    // Ghost in the Shell
    "NEURAL INTERFACE",      // Ghost in the Shell / Cyberpunk concept
    "CYBERBRAIN",           // Ghost in the Shell
    "LCL",                  // Evangelion (Link Connect Liquid)
    "MAJOR KUSANAGI",       // Ghost in the Shell
    "UNIT 01",             // Evangelion
    "TACHIKOMA",           // Ghost in the Shell
    "N2 MINE",             // Evangelion
    "PROJECT 2501",        // Ghost in the Shell
    "EVANGELION",          // Evangelion
    "A.T. FIELD",          // Evangelion (Absolute Terror Field)
    "STAND ALONE COMPLEX", // Ghost in the Shell
    "THIRD IMPACT",        // Evangelion
    "MOTOKO KUSANAGI",     // Ghost in the Shell
    "SHINJI IKARI",        // Evangelion
    "PUPPET MASTER",       // Ghost in the Shell
    "NERV HQ",             // Evangelion
};
const int NUM_EASTER_EGGS = 20;

// Screen state
char screenBuffer[256][48];  // [x][y] coordinates
bool isPositionEmpty[256][48];  // Track empty positions
int currentEasterEgg = 0;  // Current easter egg being displayed
int easterEggProgress = 0;  // Progress in displaying current easter egg
const int CHARS_PER_UPDATE = 5;  // Number of characters to update per frame
const int EMPTY_CHAR_CHANCE = 20;  // 1 in 20 chance for empty space

// Easter egg display timing
unsigned long lastEasterEggTime = 0;
const unsigned long EASTER_EGG_INTERVAL = 5000;  // 5 seconds
const unsigned long EASTER_EGG_DURATION = 3000;  // 3 seconds
bool isShowingEasterEgg = false;
int easterEggAnimationStep = 0;
const int ANIMATION_STEPS = 10;  // Number of steps to show the easter egg

void initializeScreen() {
  // Initialize screen with empty spaces
  for (int x = 0; x < DISPLAY_WIDTH; x++) {
    for (int y = 0; y < DISPLAY_HEIGHT; y++) {
      screenBuffer[x][y] = ' ';
      isPositionEmpty[x][y] = true;
    }
  }
}

char getRandomChar() {
  int chance = random(100);
  if (chance < EMPTY_CHAR_CHANCE) {
    return ' ';  // Empty space
  }
  
  int charType = random(3); // 0=letters, 1=digits, 2=symbols
  switch (charType) {
    case 0: return letters[random(strlen(letters))];
    case 1: return digits[random(strlen(digits))];
    case 2: return symbols[random(strlen(symbols))];
    default: return 'A';
  }
}

void displayVerticalEasterEgg() {
  const char* currentEgg = easterEggs[currentEasterEgg];
  int eggLength = strlen(currentEgg);
  
  // Get actual font dimensions
  int fontHeight = 10;  // 6x10 font height
  int fontWidth = 6;    // 6x10 font width
  int spacing = 2;      // Additional pixels between characters
  
  // Calculate center position
  int centerX = DISPLAY_HEIGHT / 2;
  int startY = 10;  // Start from top with some padding
  
  // Clear the entire display area
  u8g2.clearBuffer();
  
  // Draw each character in alternating pattern
  for (int i = 0; i < eggLength; i++) {
    int y = startY + (i * (fontHeight + spacing));
    
    if (i % 2 == 0) {
      // Show the actual letter for even positions
      u8g2.setCursor(centerX - (fontWidth/2), y);
      u8g2.print(currentEgg[i]);
    } else {
      // Show underscore for odd positions
      u8g2.setCursor(centerX - (fontWidth/2), y);
      u8g2.print('_');
    }
  }
  
  // Send buffer to display
  u8g2.sendBuffer();
}

void fillRandomCharacters() {
  // Fill random characters
  for (int i = 0; i < CHARS_PER_UPDATE; i++) {
    int x = random(DISPLAY_HEIGHT);
    int y = random(DISPLAY_WIDTH);
    
    // Clear the cell before drawing new character
    u8g2.setDrawColor(0);
    u8g2.drawBox(x, y, 6, 10);
    u8g2.setDrawColor(1);
    
    screenBuffer[x][y] = getRandomChar();
    isPositionEmpty[x][y] = false;
  }
  
  // Draw all characters
  for (int x = 0; x < DISPLAY_HEIGHT; x++) {
    for (int y = 0; y < DISPLAY_WIDTH; y++) {
      if (!isPositionEmpty[x][y]) {
        u8g2.setCursor(x, y + 1);
        u8g2.print(screenBuffer[x][y]);
      }
    }
  }
}

void cleanDisplay() {
  // Clear the buffer
  u8g2.clearBuffer();
  
  // Set font for better character display
  u8g2.setFont(u8g2_font_6x10_tf);
  
  // Set display rotation to 270 degrees (U8G2_R3 = 270° clockwise)
  u8g2.setDisplayRotation(U8G2_R3);
}

void renderEasterEgg() {
  if (isShowingEasterEgg) {
    displayVerticalEasterEgg();
    easterEggAnimationStep++;
    if (easterEggAnimationStep >= ANIMATION_STEPS) {
      easterEggAnimationStep = ANIMATION_STEPS - 1;
    }
  }
}

void fillRandomPixels() {
  // Calculate total pixels and target (half of total)
  const int totalPixels = DISPLAY_WIDTH * DISPLAY_HEIGHT;
  const int targetPixels = totalPixels / 2;
  int currentPixels = 0;
  
  // Set display rotation to 270 degrees (U8G2_R3 = 270° clockwise)
  u8g2.setDisplayRotation(U8G2_R3);
  
  // Fill until we reach half of the screen
  while (currentPixels < targetPixels) {
    // Generate random coordinates within valid bounds
    int x = random(0, DISPLAY_HEIGHT);  // Using HEIGHT for x since screen is rotated
    int y = random(0, DISPLAY_WIDTH);   // Using WIDTH for y since screen is rotated
    
    // Safety check for coordinates
    if (x >= 0 && x < DISPLAY_HEIGHT && y >= 0 && y < DISPLAY_WIDTH) {
      // Draw a single pixel
      u8g2.drawPixel(x, y);
      currentPixels++;
      
      // Send buffer to display every 50 pixels for faster visual feedback
      if (currentPixels % 50 == 0) {
        u8g2.sendBuffer();
        // Small delay to prevent buffer overflow
        delayMicroseconds(100);
      }
    }
  }
  
  // Final buffer send
  u8g2.sendBuffer();
}

void displayRandomCharacters() {
  // Initialize screen if needed
  static bool initialized = false;
  if (!initialized) {
    initializeScreen();
    initialized = true;
  }
  
  unsigned long currentTime = millis();
  
  // Check if it's time to show an easter egg
  if (!isShowingEasterEgg && (currentTime - lastEasterEggTime >= EASTER_EGG_INTERVAL)) {
    isShowingEasterEgg = true;
    easterEggAnimationStep = 0;
    lastEasterEggTime = currentTime;
  }
  
  if (isShowingEasterEgg) {
    if (currentTime - lastEasterEggTime < EASTER_EGG_DURATION) {
      cleanDisplay();
      renderEasterEgg();
    } else {
      // Easter egg display time is over
      isShowingEasterEgg = false;
      currentEasterEgg = (currentEasterEgg + 1) % NUM_EASTER_EGGS;
      
      // Fill with random pixels after easter egg without clearing
      fillRandomPixels();
      delay(1000);  // Show the random pixels for 1 second
      
      cleanDisplay();
      fillRandomCharacters();
    }
  } else {
    cleanDisplay();
    fillRandomCharacters();
  }
  
  // Send buffer to display
  u8g2.sendBuffer();
}

void playStartupAnimation(int width, float speed, int direction) {
  // Clear the entire buffer first
  u8g2.clearBuffer();
  
  // Get screen boundaries based on direction
  int maxPosition, startPos, wallPos;
  bool isHorizontal = (direction == 2 || direction == 4); // left-right or right-left
  
  if (isHorizontal) {
    maxPosition = DISPLAY_WIDTH;
    startPos = (direction == 2) ? 0 : DISPLAY_WIDTH;  // 2=left-to-right starts at 0, 4=right-to-left starts at width
    wallPos = (direction == 2) ? DISPLAY_WIDTH - width : width;
  } else {
    maxPosition = DISPLAY_HEIGHT;
    startPos = (direction == 1) ? 0 : DISPLAY_HEIGHT; // 1=top-to-bottom starts at 0, 3=bottom-to-top starts at height
    wallPos = (direction == 1) ? DISPLAY_HEIGHT - width : width;
  }
  
  // Determine movement direction (1=forward, -1=backward)
  int moveSign = (direction == 1 || direction == 2) ? 1 : -1;
  
  // Physics simulation for all 4 directions
  if (!bouncingBack) {
    // ACCELERATION phase - moving toward wall
    if (!atWall) {
      // Apply constant acceleration with no velocity limit
      velocity += gravity;
      
      // Debug output
      Serial.print("Direction ");
      Serial.print(direction);
      Serial.print(" - Forward: pos=");
      Serial.print(linePosition);
      Serial.print(", vel=");
      Serial.println(velocity);
      
      // Draw the scanning line based on direction
      if (isHorizontal) {
        // Draw vertical line for horizontal movement
        for (int x = linePosition; x < linePosition + width; x++) {
          if (x >= 0 && x < DISPLAY_WIDTH) {
            u8g2.drawLine(x, 0, x, DISPLAY_HEIGHT - 1);
          }
        }
      } else {
        // Draw horizontal line for vertical movement
        for (int y = linePosition; y < linePosition + width; y++) {
          if (y >= 0 && y < DISPLAY_HEIGHT) {
            u8g2.drawLine(0, y, DISPLAY_WIDTH - 1, y);
          }
        }
      }
      
      // Move line with current velocity
      linePosition += (int)(velocity * moveSign);
      
      // Apply display boundaries to keep line visible
      if (isHorizontal) {
        // Horizontal movement - clamp to display width
        if (linePosition < 0) linePosition = 0;
        if (linePosition > DISPLAY_WIDTH - width) linePosition = DISPLAY_WIDTH - width;
      } else {
        // Vertical movement - clamp to display height  
        if (linePosition < 0) linePosition = 0;
        if (linePosition > DISPLAY_HEIGHT - width) linePosition = DISPLAY_HEIGHT - width;
      }
      
      // Check if we hit the wall
      bool hitWall = false;
      if (moveSign > 0) {
        hitWall = linePosition >= wallPos;
      } else {
        hitWall = linePosition <= wallPos;
      }
      
      if (hitWall) {
        atWall = true;
        wallPauseFrames = 0;
        linePosition = wallPos; // Position at wall
        Serial.print("Hit wall with velocity: ");
        Serial.println(velocity);
      }
    } else {
      // WALL PAUSE phase
      // Draw line at wall position
      if (isHorizontal) {
        for (int x = linePosition; x < linePosition + width; x++) {
          if (x >= 0 && x < DISPLAY_WIDTH) {
            u8g2.drawLine(x, 0, x, DISPLAY_HEIGHT - 1);
          }
        }
      } else {
        for (int y = linePosition; y < linePosition + width; y++) {
          if (y >= 0 && y < DISPLAY_HEIGHT) {
            u8g2.drawLine(0, y, DISPLAY_WIDTH - 1, y);
          }
        }
      }
      
      wallPauseFrames++;
      if (wallPauseFrames >= wallPauseDuration) {
        // High-energy bounce with 50% extra energy
        float bounceMultiplier = 1.5; // Add extra energy for dynamic bounce
        float bounceVelocity = velocity * bounceMultiplier;
        
        // Start bouncing back
        bouncingBack = true;
        atWall = false;
        velocity = -bounceVelocity; // Bounce with extra energy
        Serial.print("High-energy bounce with velocity: ");
        Serial.println(velocity);
      }
    }
  } else {
    // BOUNCE-BACK phase - moving away from wall
    // Apply gravity (opposing current motion)
    velocity += gravity * moveSign; // Gravity opposes the bounce direction
    
    // Check if reached peak and should start falling back
    if ((moveSign > 0 && velocity >= 0) || (moveSign < 0 && velocity <= 0)) {
      Serial.print("Ball reached peak at position: ");
      Serial.println(linePosition);
      Serial.println("Starting to fall back...");
      
      // Switch back to forward mode
      bouncingBack = false;
      return;
    }
    
    // Debug output
    Serial.print("Direction ");
    Serial.print(direction);
    Serial.print(" - Bounce: pos=");
    Serial.print(linePosition);
    Serial.print(", vel=");
    Serial.println(velocity);
    
    // Draw the scanning line
    if (isHorizontal) {
      for (int x = linePosition; x < linePosition + width; x++) {
        if (x >= 0 && x < DISPLAY_WIDTH) {
          u8g2.drawLine(x, 0, x, DISPLAY_HEIGHT - 1);
        }
      }
    } else {
      for (int y = linePosition; y < linePosition + width; y++) {
        if (y >= 0 && y < DISPLAY_HEIGHT) {
          u8g2.drawLine(0, y, DISPLAY_WIDTH - 1, y);
        }
      }
    }
    
    // Move line with current velocity
    linePosition += (int)(velocity * moveSign);
    
    // Apply display boundaries to keep line visible
    if (isHorizontal) {
      // Horizontal movement - clamp to display width
      if (linePosition < 0) linePosition = 0;
      if (linePosition > DISPLAY_WIDTH - width) linePosition = DISPLAY_WIDTH - width;
    } else {
      // Vertical movement - clamp to display height  
      if (linePosition < 0) linePosition = 0;
      if (linePosition > DISPLAY_HEIGHT - width) linePosition = DISPLAY_HEIGHT - width;
    }
    
    // Check if returned to starting position
    bool atStart = false;
    if (moveSign > 0) {
      atStart = (linePosition <= startPos);
    } else {
      atStart = (linePosition >= startPos);
    }
    
    if (atStart) {
      linePosition = startPos;
      startupComplete = true;
      Serial.print("Ball returned to start for direction ");
      Serial.println(direction);
      Serial.println("Animation complete!");
    }
  }
  
  // Send buffer to display
  u8g2.sendBuffer();
  delayMicroseconds(500);
}

void resetStartupAnimation(int direction) {
  // Set starting position based on direction
  if (direction == 1) {        // Top to bottom
    linePosition = 0;
  } else if (direction == 2) { // Left to right  
    linePosition = 0;
  } else if (direction == 3) { // Bottom to top
    linePosition = DISPLAY_HEIGHT;
  } else if (direction == 4) { // Right to left
    linePosition = DISPLAY_WIDTH;
  }
  
  startupComplete = false;
  moveDirection = direction;
  bouncingBack = false;
  atWall = false;
  wallPauseFrames = 0;
  velocity = 0.0;
  
  Serial.print("Starting direction ");
  Serial.print(direction);
  switch(direction) {
    case 1: Serial.println(" (Top to Bottom)"); break;
    case 2: Serial.println(" (Left to Right)"); break;
    case 3: Serial.println(" (Bottom to Top)"); break;
    case 4: Serial.println(" (Right to Left)"); break;
  }
}

void setup(void) {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n=== GP1294AI RANDOM CHARACTER DISPLAY ===");
  Serial.println("Random character scrolling display...");
  
  // Initialize random seed for character generation
  randomSeed(analogRead(0));
  
  // Configure pins
  pinMode(VFD_CLK, OUTPUT);
  pinMode(VFD_DATA, OUTPUT);
  pinMode(VFD_CS, OUTPUT);
  pinMode(VFD_RESET, OUTPUT);
  
  // Reset sequence
  digitalWrite(VFD_CS, HIGH);
  digitalWrite(VFD_RESET, LOW);
  delay(100);
  digitalWrite(VFD_RESET, HIGH);
  delay(500);
  
  // Initialize display
  if (!u8g2.begin()) {
    Serial.println("ERROR: Display initialization failed!");
  } else {
    Serial.println("GP1294AI display initialized successfully!");
  }
  
  u8g2.setPowerSave(0);
  u8g2.setContrast(255);  // Maximum brightness
  
  // Fill screen with random pixels during startup
  Serial.println("Filling screen with random pixels...");
  fillRandomPixels();
  delay(1000);  // Show the random pixels for 1 second
  
  // Enable random character display
  showRandomChars = true;
  
  Serial.println("Starting random character display...");
  Serial.println("Refresh rate: 10 FPS (100ms between updates)");
  Serial.println("1000-character buffer with moving window scrolling");
}

void loop(void) {
  unsigned long currentTime = millis();
  
  // Display random characters at 10 FPS (100ms between updates)
  if (currentTime - lastRandomUpdate >= RANDOM_REFRESH_DELAY) {
    lastRandomUpdate = currentTime;
    displayRandomCharacters();
  }
}

