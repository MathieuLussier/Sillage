#pragma once

namespace sillage::mix {
// A partner may start a shared cue, but cannot consume the listener's next
// attack. Once claimed, both listeners' repetitions obey the full cooldown.
struct Gate {
    bool personal = false;
    bool admits(float remaining, bool local) const {
        return remaining <= 0 || (local && !personal);
    }
};
inline bool room(bool local, int common, int total, float noise, bool attack) {
    // Two common slots for the player's swing and contact, with alerts above 21.
    return common < (local ? 7 : 5) && total < (local ? 21 : 19)
        && (local || attack || noise <= 1.85f);
}
}
