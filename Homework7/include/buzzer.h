#pragma once

enum class SoundEffect {
    TICK,         // ticking for last seconds
    HIT,          // success: target hit / correct cut
    MODULE_CLEAR, // you have completed a stage
    PENALTY,      // mistake (-5s)
    WIN,          // bomb defused
    BOOM          // explosion
};

void buzzerInit();
void buzzerPlay(SoundEffect effect);