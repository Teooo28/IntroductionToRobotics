#pragma once

void storageInit();
int  storageGetBestTimeSec();
int  storageGetWinCount();

// Increments total wins, updates best remaining time if beaten, and commits to NVS.
// Returns true if a new time record was set.
bool storageRecordWin(int timeLeftSec);
