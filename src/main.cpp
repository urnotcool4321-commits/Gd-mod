#include <Geode/Geode.hpp>
#include <Geode/utils/Keyboard.hpp>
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

    bool isVanillaJump(enumKeyCodes k) {
        return k == KEY_Space || k == KEY_Up || k == KEY_W;
    }

    void resetState(bool releaseIfHeld) {
        bool held = g_k1Down || g_k2Down;
        g_k1Down = false;
        g_k2Down = false;
        if (releaseIfHeld && held) {
            if (auto pl = PlayLayer::get()) {
                if (pl->m_player1) pl->m_player1->releaseButton(PlayerButton::Jump);
            }
        }
    }
}

$on_mod(Loaded) {
    KeyboardInputEvent().listen([](KeyboardInputData& data) {
        auto pl = PlayLayer::get();
        if (!pl || !pl->m_player1 || g_paused) {
            return ListenerResult::Propagate;
        }

        auto k1 = parseKey(Mod::get()->getSettingValue<std::string>("key-1"), KEY_Z);
        auto k2 = parseKey(Mod::get()->getSettingValue<std::string>("key-2"), KEY_X);

        if (data.key == k1 || data.key == k2) {
            if (data.action == KeyboardInputData::Action::Repeat) {
                return ListenerResult::Stop;
            }

            bool& self = (data.key == k1) ? g_k1Down : g_k2Down;
            bool wasHeld = g_k1Down || g_k2Down;

            if (data.action == KeyboardInputData::Action::Press) {
                if (!self) {
                    self = true;
                    if (!wasHeld) {
                        pl->m_player1->pushButton(PlayerButton::Jump);
                    }
                }
            } else if (data.action == KeyboardInputData::Action::Release) {
                if (self) {
                    self = false;
                    if (!(g_k1Down || g_k2Down)) {
                        pl->m_player1->releaseButton(PlayerButton::Jump);
                    }
                }
            }
            return ListenerResult::Stop;
        }

        if (Mod::get()->getSettingValue<bool>("block-vanilla") && isVanillaJump(data.key)) {
            return ListenerResult::Stop;
        }

        return ListenerResult::Propagate;
    }).leak();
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
