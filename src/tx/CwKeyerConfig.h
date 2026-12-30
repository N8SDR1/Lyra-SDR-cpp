// Lyra — settings for the CW keyer inside a Protocol 2 radio.
#pragma once

namespace lyra::tx {

struct CwKeyerConfig {
    bool on = false;            // the radio reads the paddle (CW modes only)
    bool iambic = true;         // off = straight key
    bool modeB = false;
    bool reverse = false;
    bool strictSpacing = false;
    bool breakIn = true;        // off = only while transmit is held
    int  speedWpm = 25;
    int  weight = 50;
    int  hangMs = 300;
    int  rfDelayMs = 0;         // wanted; the radio's limit is applied later
    bool sidetone = true;
    int  sidetoneLevel = 64;    // 0..127
    int  sidetoneHz = 700;

    bool operator==(const CwKeyerConfig &) const = default;
};

}  // namespace lyra::tx
