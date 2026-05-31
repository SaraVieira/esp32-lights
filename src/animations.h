#pragma once

#include <Arduino.h>
#include <FastLED.h>

#define WIDTH 8
#define HEIGHT 8
#define NUM_LEDS (WIDTH * HEIGHT)

extern CRGB leds[];

int xyToIndex(int x, int y);

struct Animation
{
  const char *name;
  void (*draw)();
  unsigned long interval;
};

extern Animation animations[];
extern const int ANIM_COUNT;
extern int currentAnim;

void setAnimation(const char *name);
