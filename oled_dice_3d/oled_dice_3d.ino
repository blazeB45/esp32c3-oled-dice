/*
  Two 3D dice thrown on a 0.91" SSD1306 OLED (128x32, I2C)
  Board : ESP32-C3 SuperMini
  SDA   : GPIO8
  SCL   : GPIO9
  Each die is an isometric cube: a front face, a top face and a stippled right face.
  The dice fly in on an arc while tumbling, bounce three times, and the sum is shown.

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

// ── 3-D cube geometry ────────────────────────────────────────────────────────
// Each die is an isometric-style cube:
//   front face : FW x FH  at (x, y)
//   top face   : sheared trapezoid above front
//   right face : sheared trapezoid to the right
// Dimensions tuned for 128x32:
#define FW   18   // front face width
#define FH   18   // front face height
#define OX    5   // x-offset for top/right depth (isometric depth)
#define OY    4   // y-offset for top/right depth
#define DOT_R 1   // pip radius on front face

// ── Draw pip on front face ───────────────────────────────────────────────────
// fx,fy = front face top-left; px,py = pip centre offset inside face
void pip(int fx, int fy, int px, int py) {
  display.fillCircle(fx + px, fy + py, DOT_R, SSD1306_BLACK);
}

// ── Draw a 3-D die cube ──────────────────────────────────────────────────────
// (x,y) = top-left corner of the front face
// face  = value 1-6 shown on front
void drawDie3D(int x, int y, int face) {
  // ── Front face (filled white, then border) ──────────────────────────────
  int fx = x;
  int fy = y;
  display.fillRect(fx, fy, FW, FH, SSD1306_WHITE);
  display.drawRect(fx, fy, FW, FH, SSD1306_WHITE);

  // ── Top face (parallelogram above front) ────────────────────────────────
  // Corners: front top-left shifted up-right, front top-right shifted up-right
  // BL = (fx,      fy)
  // BR = (fx+FW-1, fy)
  // TR = (fx+FW-1+OX, fy-OY)
  // TL = (fx+OX,      fy-OY)
  display.fillTriangle(fx,          fy,
                        fx + FW - 1, fy,
                        fx + FW - 1 + OX, fy - OY,
                        SSD1306_WHITE);
  display.fillTriangle(fx,              fy,
                        fx + OX,          fy - OY,
                        fx + FW - 1 + OX, fy - OY,
                        SSD1306_WHITE);
  // Top face border
  display.drawLine(fx,              fy,       fx + OX,          fy - OY,      SSD1306_BLACK);
  display.drawLine(fx + OX,         fy - OY,  fx + FW - 1 + OX, fy - OY,      SSD1306_BLACK);
  display.drawLine(fx + FW - 1 + OX,fy - OY,  fx + FW - 1,      fy,           SSD1306_BLACK);
  // (bottom of top face = top of front face, shared)

  // ── Right face (parallelogram to the right of front) ────────────────────
  // 4 corners (screen coords):
  //   TL = (fx+FW-1,        fy)
  //   TR = (fx+FW-1+OX,     fy-OY)
  //   BR = (fx+FW-1+OX,     fy+FH-1-OY)
  //   BL = (fx+FW-1,        fy+FH-1)
  // Fill white
  display.fillTriangle(fx+FW-1,      fy,
                        fx+FW-1+OX,   fy-OY,
                        fx+FW-1+OX,   fy+FH-1-OY, SSD1306_WHITE);
  display.fillTriangle(fx+FW-1,      fy,
                        fx+FW-1,      fy+FH-1,
                        fx+FW-1+OX,   fy+FH-1-OY, SSD1306_WHITE);

  // Checkerboard stipple for "darker" shading – draw black on even (col+row) pixels
  // Right face occupies columns fx+FW-1 .. fx+FW-1+OX  (OX=5, so 6 columns)
  // Row range: fy-OY .. fy+FH-1
  // Left edge at col c: y goes from fy + (c-(FW-1)) * (-(float)OY/OX)
  //                               to fy + FH - 1 + (c-(FW-1)) * (-(float)OY/OX)
  for (int col = fx+FW-1; col <= fx+FW-1+OX; col++) {
    int dc = col - (fx+FW-1);  // 0..OX
    int yTop = fy    - (int)((float)dc * OY / OX + 0.5f);
    int yBot = fy+FH-1 - (int)((float)dc * OY / OX + 0.5f);
    for (int row = yTop; row <= yBot; row++) {
      if (row < 0 || row >= SCREEN_HEIGHT) continue;
      if ((col + row) % 2 == 0)
        display.drawPixel(col, row, SSD1306_BLACK);
    }
  }

  // Right face border
  display.drawLine(fx+FW-1,      fy,          fx+FW-1+OX, fy-OY,        SSD1306_BLACK);
  display.drawLine(fx+FW-1+OX,   fy-OY,       fx+FW-1+OX, fy+FH-1-OY,  SSD1306_BLACK);
  display.drawLine(fx+FW-1+OX,   fy+FH-1-OY,  fx+FW-1,    fy+FH-1,     SSD1306_BLACK);
  display.drawLine(fx+FW-1,      fy+FH-1,     fx+FW-1,    fy,           SSD1306_BLACK);

  // ── Pips on right face (opposite of front: 1↔6, 2↔5, 3↔4) ───────────────
  // The right face is only OX=5 pixels wide so pips are single pixels (no circle).
  // We map a 3x2 pip grid into the skewed parallelogram.
  // U axis (across): 3 cols at u = 1, 2.5, 4  (out of OX=5)
  // V axis (down):   2 rows at v = 5, 13       (out of FH=18)
  // Skew: for each unit right (u), y shifts up by OY/OX
  {
    int rface = 7 - face;  // opposite face value
    // pip on right face: screen x = fx+FW-1+u,  screen y = fy+v - round(u*OY/OX)
    // We use only single pixels (drawPixel) – face is too narrow for circles.
    #define RPIP(u,v) {       int px = fx+FW-1+(u);       int py = fy+(v) - (int)((float)(u)*OY/OX + 0.5f);       if (px >= 0 && px < SCREEN_WIDTH && py >= 0 && py < SCREEN_HEIGHT)         display.drawPixel(px, py, SSD1306_BLACK);     }
    // Col positions u: left=1, mid=3, right=4  (within 0..OX=5)
    // Row positions v: top=4, mid=9, bot=14
    int ru1=1, ru2=3, ru3=4;
    int rv1=4, rv2=9, rv3=14;
    switch (rface) {
      case 1: RPIP(ru2,rv2); break;
      case 2: RPIP(ru1,rv1); RPIP(ru3,rv3); break;
      case 3: RPIP(ru1,rv1); RPIP(ru2,rv2); RPIP(ru3,rv3); break;
      case 4: RPIP(ru1,rv1); RPIP(ru3,rv1); RPIP(ru1,rv3); RPIP(ru3,rv3); break;
      case 5: RPIP(ru1,rv1); RPIP(ru3,rv1); RPIP(ru2,rv2);
              RPIP(ru1,rv3); RPIP(ru3,rv3); break;
      case 6: RPIP(ru1,rv1); RPIP(ru3,rv1); RPIP(ru1,rv2);
              RPIP(ru3,rv2); RPIP(ru1,rv3); RPIP(ru3,rv3); break;
    }
    #undef RPIP
  }

  // ── Front face border (drawn last to be crisp) ───────────────────────────
  display.drawRect(fx, fy, FW, FH, SSD1306_BLACK);

  // ── Pips on front face ───────────────────────────────────────────────────
  // Grid offsets inside FW=18, FH=18:  cols at 4, 9, 14 / rows at 4, 9, 14
  int c1 = 4, c2 = 9, c3 = 14;
  int r1 = 4, r2 = 9, r3 = 14;
  switch (face) {
    case 1:
      pip(fx, fy, c2, r2); break;
    case 2:
      pip(fx, fy, c1, r1); pip(fx, fy, c3, r3); break;
    case 3:
      pip(fx, fy, c1, r1); pip(fx, fy, c2, r2); pip(fx, fy, c3, r3); break;
    case 4:
      pip(fx, fy, c1, r1); pip(fx, fy, c3, r1);
      pip(fx, fy, c1, r3); pip(fx, fy, c3, r3); break;
    case 5:
      pip(fx, fy, c1, r1); pip(fx, fy, c3, r1);
      pip(fx, fy, c2, r2);
      pip(fx, fy, c1, r3); pip(fx, fy, c3, r3); break;
    case 6:
      pip(fx, fy, c1, r1); pip(fx, fy, c3, r1);
      pip(fx, fy, c1, r2); pip(fx, fy, c3, r2);
      pip(fx, fy, c1, r3); pip(fx, fy, c3, r3); break;
  }
}

// ── Final resting X positions ────────────────────────────────────────────────
// Total die width with depth = FW + OX = 23
// Two dice + gap centred in 128px:  (128 - 2*23 - 10) / 2 = 36 left margin
#define DIE_W     (FW + OX)   // 23
#define DIE1_X    8
#define DIE2_X    (SCREEN_WIDTH - DIE_W - 8)   // = 97
// Vertical: keep cube (FH+OY = 22) centred in 32px => y = (32-22)/2 = 5
#define DIE_Y     5

// ── Draw both dice at given x positions ─────────────────────────────────────
void drawBoth(int x1, int y1, int x2, int y2, int f1, int f2) {
  display.clearDisplay();
  // Only draw if at least partially on screen
  if (x1 + DIE_W > 0 && x1 < SCREEN_WIDTH) drawDie3D(x1, y1, f1);
  if (x2 + DIE_W > 0 && x2 < SCREEN_WIDTH) drawDie3D(x2, y2, f2);
  display.display();
}

// ── Full roll animation ──────────────────────────────────────────────────────
void rollDice(int result1, int result2) {

  // ── Phase 1: slide in from left with arc (y bounces) + tumbling faces ───
  // Die1 leads, die2 trails by the same gap as their final resting distance
  int gap    = DIE2_X - DIE1_X;           // = 89px
  int travel = DIE2_X - (-DIE_W);         // distance die2 covers
  int steps  = 36;

  for (int i = 0; i <= steps; i++) {
    float t    = (float)i / steps;
    // Quadratic ease-out for horizontal
    float ease = 1.0f - (1.0f - t) * (1.0f - t);

    int x2 = -DIE_W + (int)(ease * travel);
    int x1 = x2 - gap;

    // Vertical arc: sine bump so dice appear to fly in and land
    // Peak at t=0.4, land at t=1.0
    float arc = sinf(t * 3.14159f);   // 0→1→0 over the travel
    int dy1 = -(int)(arc * 8);        // up to 8px above resting y
    int dy2 = -(int)(arc * 6);        // die2 slightly lower arc

    // Tumbling: cycle through faces rapidly at start, slow at end
    int tumbleRate = max(1, (int)(6 * (1.0f - t)));
    int f1 = (i / max(1, tumbleRate)) % 6 + 1;
    int f2 = ((i + 3) / max(1, tumbleRate)) % 6 + 1;

    drawBoth(x1, DIE_Y + dy1, x2, DIE_Y + dy2, f1, f2);
    delay(16);
  }

  // ── Phase 2: settle bounce at final position ─────────────────────────────
  // Three diminishing bounces
  int bounceH[] = { 5, 3, 1 };
  for (int b = 0; b < 3; b++) {
    // Up
    drawBoth(DIE1_X, DIE_Y - bounceH[b], DIE2_X, DIE_Y - bounceH[b],
             (esp_random() % 6) + 1, (esp_random() % 6) + 1);
    delay(50);
    // Down
    drawBoth(DIE1_X, DIE_Y, DIE2_X, DIE_Y,
             (esp_random() % 6) + 1, (esp_random() % 6) + 1);
    delay(60 + b * 20);
  }

  // ── Phase 3: final face snap ─────────────────────────────────────────────
  drawBoth(DIE1_X, DIE_Y, DIE2_X, DIE_Y, result1, result2);
  delay(300);
}

// ── Show final faces + sum ───────────────────────────────────────────────────
void showSum(int result1, int result2) {
  display.clearDisplay();
  drawDie3D(DIE1_X, DIE_Y, result1);
  drawDie3D(DIE2_X, DIE_Y, result2);

  // Sum centred in the gap between the two dice
  int gapCX = (DIE1_X + DIE_W + DIE2_X) / 2;
  char buf[4];
  snprintf(buf, sizeof(buf), "%d", result1 + result2);
  int tw = strlen(buf) * 6;
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(gapCX - tw / 2, 13);
  display.print(buf);
  display.display();
  delay(2800);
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
  delay(1800);
  int r1 = random(1, 7);
  int r2 = random(1, 7);
  rollDice(r1, r2);
  showSum(r1, r2);
}
