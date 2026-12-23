#pragma once
#include <stdint.h>

enum class Gesture { None, Single, Double, Triple, Long };

class Button {
    bool raw = false, stable = false, held = false;
    uint32_t changedAt = 0, pressedAt = 0, releasedAt = 0;
    unsigned count = 0;
public:
    static constexpr uint32_t debounce = 35;
    static constexpr uint32_t clickWindow = 320;
    static constexpr uint32_t longPress = 850;

    // active = true lorsque le bouton est enfoncé.
    Gesture update(bool active, uint32_t now) {
        if (active != raw) {
            raw = active;
            changedAt = now;
        }

        if (raw != stable && uint32_t(now - changedAt) >= debounce) {
            stable = raw;
            if (stable) {
                pressedAt = now;
                held = false;
            } else if (!held) {
                releasedAt = now;
                if (++count == 3) {
                    count = 0;
                    return Gesture::Triple;
                }
            }
        }

        if (stable && !held && uint32_t(now - pressedAt) >= longPress) {
            held = true;
            count = 0;
            return Gesture::Long;
        }

        if (!raw && !stable && count && uint32_t(now - releasedAt) >= clickWindow) {
            Gesture event = count == 1 ? Gesture::Single : Gesture::Double;
            count = 0;
            return event;
        }

        return Gesture::None;
    }

    // EXT1 prouve qu'un appui a eu lieu, même s'il est déjà relâché
    // au moment où le CPU finit son démarrage.
    void wakePress(bool active, uint32_t now) {
        raw = stable = active;
        held = false;
        changedAt = pressedAt = releasedAt = now;
        count = active ? 0 : 1;
    }

    // Ignore un bouton resté enfoncé pendant le rafraîchissement.
    void reset(bool active, uint32_t now) {
        raw = stable = active;
        held = active;
        changedAt = pressedAt = releasedAt = now;
        count = 0;
    }
};
