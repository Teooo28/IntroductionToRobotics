#pragma once

void wiresInit();
bool wiresAllConnected();
bool wiresIsConnected(int index); // 0 = RED, 1 = GREEN, 2 = BLUE
void wiresResetTracking();
int  wiresGetPulled();            // Returns 0..2 when a wire is pulled, or -1 if none