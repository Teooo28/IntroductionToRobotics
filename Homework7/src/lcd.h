#pragma once
#include <cstdint>

void lcdInit();
void lcdClear();
void lcdSetCursor(uint8_t col, uint8_t row);
void lcdPrint(const char *text);
void lcdWriteChar(uint8_t c);
void lcdCreateChar(uint8_t slot, const uint8_t pattern[8]);