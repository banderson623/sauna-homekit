#pragma once
#include "Arduino.h"
#include "ButtonHold.h"
#include "PanelDecoder.h"
bool pressing();
bool pressButton(int key, int reads);
bool holdButton(int key, int from, int to, int stopShort);
void releaseHold();
