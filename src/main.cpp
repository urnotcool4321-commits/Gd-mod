#include <Geode/Geode.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

namespace {
    bool g_k1Down = false;
    bool g_k2Down = false;
    bool g_paused = false;

    enumKeyCodes parseKey(std::string const& s, enumKeyCodes fallback) {
        if (s.size() == 1 && s[0] >= 'A' && s[0] <= 'Z') {
            return static_cast<enumKeyCodes>(static_cast<int>(KEY_A) + (s[0] - 'A'));
        }
        return fallback;
    }

    enumKeyCodes key1() { return parseKey(Mod::get()->getSettingValue<std::string>("key-1"), KEY_Z); }
    enumKeyCodes key2() { return parseKey(Mod::get()->getSettingValue<std::string>("key-2"), KEY_X); }

    bool isVanillaJump(enumKeyCodes k) {
        return k == KEY_Space || k == KEY_Up || k == KEY_W;
    }

    void resetState(bool releaseIfHeld) {
        bool held = g_k1Down || g_k2Down;
        g_k1Down = false;
        g_k2Down = false;
        if (releaseIfHeld && held) {
            if (auto pl = PlayLayer::get()) {
                pl->releaseButton(1, true);
            }
        }
    }
}

class $modify(DJKPlayLayer, PlayLayer) {
    void resetLevel() {
        resetState(false);
        PlayLayer::resetLevel();
    }

    void pauseGame(bool p0) {
        g_paused = true;
        resetState(true);
        PlayLayer::pauseGame(p0);
    }

    void resume() {
        g_paused = false;
        resetState(false);
        PlayLayer::resume();
    }

    void onQuit() {
        g_paused = false;
        resetState(false);
        PlayLayer::onQuit();
    }
};

class $modify(DJKKeyboard, CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool repeat, double timestamp) {
        auto pl = PlayLayer::get();
        if (!pl || g_paused) {
            return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, repeat, timestamp);
        }

        auto k1 = key1();
        auto k2 = key2();

        if (key == k1 || key == k2) {
            if (repeat) return true;

            bool& self = (key == k1) ? g_k1Down : g_k2Down;
            bool wasHeld = g_k1Down || g_k2Down;

            if (down) {
                if (self) return true;
                self = true;
                if (!wasHeld) {
                    pl->pushButton(1, true);
                }
            } else {
                if (!self) return true;
                self = false;
                if (!(g_k1Down || g_k2Down)) {
                    pl->releaseButton(1, true);
                }
            }
            return true;
        }

        if (Mod::get()->getSettingValue<bool>("block-vanilla") && isVanillaJump(key)) {
            return true;
        }

        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, repeat, timestamp);
    }
};
