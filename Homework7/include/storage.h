#pragma once

void storageInit();
int  storageGetBestTimeSec(); // fastest defuse time in seconds (0 = none)
int  storageGetWinCount();

// Best time = fastest defuse (seconds spent, lower is better). 0 means no record yet.
// Increments total wins, updates the best time if beaten, and commits to NVS.
// Returns true if a new time record was set.
bool storageRecordWin(int timeTakenSec);
