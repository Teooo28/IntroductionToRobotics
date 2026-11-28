#pragma once

void ultrasonicInit();

// returns the last measured distance in centimeters, or -1 if no echo was received within the timeout period
float ultrasonicGetDistanceCm();