#pragma once

enum class TiltDir {
    LEFT,
    CENTER,
    RIGHT
};

void    mpuInit();
float   mpuGetAccelX();   // in g (-2.0 .. +2.0)
float   mpuGetAccelY();   // in g (-2.0 .. +2.0)
TiltDir mpuGetTiltDir();  // LEFT / CENTER / RIGHT with hysteresis