/*
  Two dice thrown with animation on a 0.91" SSD1306 OLED (128x32, I2C)
  Board : ESP32-C3 SuperMini
  SDA   : GPIO8
  SCL   : GPIO9
  A new throw starts automatically every few seconds: the dice slide in with an
  ease-out, flicker through random faces, bounce, and the sum is shown between them.

  Libraries (Library Manager): Adafruit SSD1306, Adafruit GFX Library
*/
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT  32
#define OLED_ADDR     0x3C
#define SDA_PIN       8
#define SCL_PIN       9

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ── Die geometry (26×26 fits two side-by-side with gap on 128×32) ────────────
#define DIE_SIZE  26   // outer square side
#define DIE_R      3   // corner radius
#define DOT_R      2   // pip radius
// Pips sit on a 3x3 grid at 6, 13 and 20 px from the die's top-left corner;
// the pips of each face are listed in drawDie().
void drawDie(int x, int y, int face) {
  // Body with rounded corners
  display.fillRoundRect(x, y, DIE_SIZE, DIE_SIZE, DIE_R, SSD1306_WHITE);
  display.drawRoundRect(x, y, DIE_SIZE, DIE_SIZE, DIE_R, SSD1306_WHITE);

  // Pip positions relative to x,y
  int tl_x = x + 6,  tl_y = y + 6;
  int tc_x = x + 13, tc_y = y + 6;
  int tr_x = x + 20, tr_y = y + 6;
  int ml_x = x + 6,  ml_y = y + 13;
  int mc_x = x + 13, mc_y = y + 13;  // true centre
  int mr_x = x + 20, mr_y = y + 13;
  int bl_x = x + 6,  bl_y = y + 20;
  int bc_x = x + 13, bc_y = y + 20;
  int br_x = x + 20, br_y = y + 20;

  // Draw pips in BLACK on white die face
  switch (face) {
    case 1:
      display.fillCircle(mc_x, mc_y, DOT_R, SSD1306_BLACK);
      break;
    case 2:
      display.fillCircle(tl_x, tl_y, DOT_R, SSD1306_BLACK);
      display.fillCircle(br_x, br_y, DOT_R, SSD1306_BLACK);
      break;
    case 3:
      display.fillCircle(tl_x, tl_y, DOT_R, SSD1306_BLACK);
      display.fillCircle(mc_x, mc_y, DOT_R, SSD1306_BLACK);
      display.fillCircle(br_x, br_y, DOT_R, SSD1306_BLACK);
      break;
    case 4:
      display.fillCircle(tl_x, tl_y, DOT_R, SSD1306_BLACK);
      display.fillCircle(tr_x, tr_y, DOT_R, SSD1306_BLACK);
      display.fillCircle(bl_x, bl_y, DOT_R, SSD1306_BLACK);
      display.fillCircle(br_x, br_y, DOT_R, SSD1306_BLACK);
      break;
    case 5:
      display.fillCircle(tl_x, tl_y, DOT_R, SSD1306_BLACK);
      display.fillCircle(tr_x, tr_y, DOT_R, SSD1306_BLACK);
      display.fillCircle(mc_x, mc_y, DOT_R, SSD1306_BLACK);
      display.fillCircle(bl_x, bl_y, DOT_R, SSD1306_BLACK);
      display.fillCircle(br_x, br_y, DOT_R, SSD1306_BLACK);
      break;
    case 6:
      display.fillCircle(tl_x, tl_y, DOT_R, SSD1306_BLACK);
      display.fillCircle(tr_x, tr_y, DOT_R, SSD1306_BLACK);
      display.fillCircle(ml_x, ml_y, DOT_R, SSD1306_BLACK);
      display.fillCircle(mr_x, mr_y, DOT_R, SSD1306_BLACK);
      display.fillCircle(bl_x, bl_y, DOT_R, SSD1306_BLACK);
      display.fillCircle(br_x, br_y, DOT_R, SSD1306_BLACK);
      break;
  }
}

// Die X positions: left die at x=10, right die at x=92 (centred with gap)
#define DIE1_X  10
#define DIE2_X  92
#define DIE_Y    3   // centred in 32px: (32-26)/2 = 3

// ── Roll animation: slide in from left, flicker, land on final ───────────────
void rollDice(int result1, int result2) {

  // Phase 1: both dice slide in from off-screen left, showing random faces.
  // Die 2 travels from just off-screen on the left to DIE2_X; die 1 follows it
  // at a fixed distance of (DIE2_X - DIE1_X) pixels, so it lands on DIE1_X.
  int travel = DIE2_X - (-DIE_SIZE);   // total distance die2 must cover
  int steps  = 28;
  for (int i = 0; i <= steps; i++) {
    // Ease-out: fast start, slows near end
    float t    = (float)i / steps;
    float ease = 1.0f - (1.0f - t) * (1.0f - t);  // quadratic ease-out

    int x2 = -DIE_SIZE + (int)(ease * travel);          // die2 position
    int x1 = x2 - (DIE2_X - DIE1_X);                   // die 1 stays a fixed distance behind die 2

    int r1 = (esp_random() % 6) + 1;
    int r2 = (esp_random() % 6) + 1;
    display.clearDisplay();
    if (x1 + DIE_SIZE > 0)               drawDie(x1, DIE_Y, r1);
    if (x2 + DIE_SIZE > 0 && x2 < SCREEN_WIDTH) drawDie(x2, DIE_Y, r2);
    display.display();
    delay(18);
  }

  // Phase 2: fast random flicker in final positions (shake/tumble effect)
  for (int i = 0; i < 16; i++) {
    int r1 = (esp_random() % 6) + 1;
    int r2 = (esp_random() % 6) + 1;
    display.clearDisplay();
    drawDie(DIE1_X, DIE_Y, r1);
    drawDie(DIE2_X, DIE_Y, r2);
    display.display();
    delay(35 + i * 9);   // gradually slow down
  }

  // Phase 3: land on final values
  display.clearDisplay();
  drawDie(DIE1_X, DIE_Y, result1);
  drawDie(DIE2_X, DIE_Y, result2);
  display.display();
  delay(120);

  // Bounce: shift 2px down then back, twice
  for (int b = 0; b < 2; b++) {
    display.clearDisplay();
    drawDie(DIE1_X, DIE_Y + 2, result1);
    drawDie(DIE2_X, DIE_Y + 2, result2);
    display.display();
    delay(60);
    display.clearDisplay();
    drawDie(DIE1_X, DIE_Y, result1);
    drawDie(DIE2_X, DIE_Y, result2);
    display.display();
    delay(80);
  }
}

// ── Show sum briefly in the gap between dice ─────────────────────────────────
void showSum(int result1, int result2) {
  int total = result1 + result2;
  display.clearDisplay();
  drawDie(DIE1_X, DIE_Y, result1);
  drawDie(DIE2_X, DIE_Y, result2);

  // Print sum centred in the gap (x=36..91 = 56px wide, centre x=64)
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  // Two-digit sum, centre it
  char buf[4];
  snprintf(buf, sizeof(buf), "%d", total);
  int tw = strlen(buf) * 6;
  display.setCursor(64 - tw / 2, 12);
  display.print(buf);
  display.display();
  delay(2500);
}

// ── Setup ────────────────────────────────────────────────────────────────────
void setup() {
  Wire.begin(SDA_PIN, SCL_PIN);
  randomSeed(esp_random());

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    for (;;);
  }

  display.clearDisplay();
  display.display();
  delay(400);

  int r1 = random(1, 7);
  int r2 = random(1, 7);
  rollDice(r1, r2);
  showSum(r1, r2);
}

void loop() {
  delay(2000);

  int r1 = random(1, 7);
  int r2 = random(1, 7);
  rollDice(r1, r2);
  showSum(r1, r2);
}
