#pragma once

void ldrInit();
void ldrCalibrateAmbient(); // measures ambient light and sets threshold for ldrIsCovered()
int  ldrReadRaw();          // Returns the raw ADC value (0–4095)
bool ldrIsCovered();        // True when the LDR is covered (dark), false when exposed to light