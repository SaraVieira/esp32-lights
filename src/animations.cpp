#include "animations.h"

int currentAnim = 0;

static void animRainbow()
{
  static uint8_t hue = 0;
  fill_rainbow(leds, NUM_LEDS, hue++, 4);
}

static void animSparkle()
{
  fadeToBlackBy(leds, NUM_LEDS, 40);
  int i = random(NUM_LEDS);
  leds[i] = CHSV(random(255), 255, 255);
}

static void animWave()
{
  static uint8_t hue = 0;
  for (int x = 0; x < WIDTH; x++)
  {
    uint8_t brightness = sin8(x * 32 + hue);
    for (int y = 0; y < HEIGHT; y++)
    {
      leds[xyToIndex(x, y)] = CHSV(hue + x * 4, 255, brightness);
    }
  }
  hue++;
}

static void animPulse()
{
  static uint8_t hue = 0;
  static uint8_t beat = 0;
  uint8_t brightness = sin8(beat);
  fill_solid(leds, NUM_LEDS, CHSV(hue, 255, brightness));
  beat += 2;
  EVERY_N_MILLISECONDS(50) { hue++; }
}

static void animSnake()
{
  static int pos[3][2] = {{4, 4}, {3, 4}, {2, 4}};
  static int dirX = 1, dirY = 0;
  static uint8_t hue = 0;

  fadeToBlackBy(leds, NUM_LEDS, 30);

  int newX = (pos[0][1] + dirX + WIDTH) % WIDTH;
  int newY = (pos[0][0] + dirY + HEIGHT) % HEIGHT;

  memmove(&pos[1][0], &pos[0][0], 2 * 2 * sizeof(int));
  pos[0][0] = newY;
  pos[0][1] = newX;

  for (int i = 0; i < 3; i++)
  {
    leds[xyToIndex(pos[i][1], pos[i][0])] = CHSV(hue, 255, 255 - i * 40);
  }

  EVERY_N_MILLISECONDS(1000)
  {
    uint8_t r = random(4);
    if (r == 0)      { dirX = 1; dirY = 0; }
    else if (r == 1) { dirX = -1; dirY = 0; }
    else if (r == 2) { dirX = 0; dirY = 1; }
    else             { dirX = 0; dirY = -1; }
  }
  EVERY_N_MILLISECONDS(5000) { hue += 32; }
}

Animation animations[] = {
    {"rainbow", animRainbow, 20},
    {"sparkle", animSparkle, 30},
    {"wave",    animWave,    30},
    {"pulse",   animPulse,   30},
    {"snake",   animSnake,   120},
};
const int ANIM_COUNT = sizeof(animations) / sizeof(Animation);

void setAnimation(const char *name)
{
  for (int i = 0; i < ANIM_COUNT; i++)
  {
    if (strcmp(animations[i].name, name) == 0)
    {
      currentAnim = i;
      FastLED.clear();
      Serial.printf("animation: %s\n", name);
      return;
    }
  }
}
