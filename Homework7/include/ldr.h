#pragma once

void ldrInit();
void ldrCalibrateAmbient(); // restarts ambient tracking from the current reading (non-blocking)
int  ldrReadRaw();          // Returns the raw ADC value (0–4095)
bool ldrIsCovered();        // True when the LDR is covered (dark), false when exposed to light