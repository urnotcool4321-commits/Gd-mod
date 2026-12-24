#include <Geode/Geode.hpp>
#include <Geode/utils/Keyboard.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

namespace {
    bool g_p1k1Down = false;
    bool g_p1k2Down = false;
    bool g_p2k1Down = false;
    bool g_p2k2Down = false;
    bool g_paused = false;

    bool matchesBind(std::string const& settingID, enumKeyCodes pressedKey) {
        if (pressedKey == KEY_Unknown || pressedKey == KEY_None) return false;
        auto binds = Mod::get()->getSettingValue<std::vector<Keybind>>(settingID);
        for (auto const& bind : binds) {
            if (bind.key == pressedKey) {
                return true;
            }
        }
        return false;
    }

    bool isVanillaJump(enumKeyCodes k) {
        return k == KEY_Space || k == KEY_Up || k == KEY_W;
    }

    void resetState(bool releaseIfHeld) {
        bool p1Held = g_p1k1Down || g_p1k2Down;
        bool p2Held = g_p2k1Down || g_p2k2Down;
        g_p1k1Down = false;
        g_p1k2Down = false;
        g_p2k1Down = false;
        g_p2k2Down = false;

        if (releaseIfHeld) {
            if (auto pl = PlayLayer::get()) {
                if (p1Held && pl->m_player1) pl->m_player1->releaseButton(PlayerButton::Jump);
                if (p2Held && pl->m_player2) pl->m_player2->releaseButton(PlayerButton::Jump);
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

        bool isP1K1 = matchesBind("key-1", data.key);
        bool isP1K2 = matchesBind("key-2", data.key);
        bool isP2K1 = matchesBind("p2-key-1", data.key);
        bool isP2K2 = matchesBind("p2-key-2", data.key);

        // --- Player 1 ---
        if (isP1K1 || isP1K2) {
            if (data.action == KeyboardInputData::Action::Repeat) return ListenerResult::Stop;

            bool& self = isP1K1 ? g_p1k1Down : g_p1k2Down;
            bool wasHeld = g_p1k1Down || g_p1k2Down;

            if (data.action == KeyboardInputData::Action::Press) {
                if (!self) {
                    self = true;
                    if (!wasHeld) pl->m_player1->pushButton(PlayerButton::Jump);
                }
            } else if (data.action == KeyboardInputData::Action::Release) {
                if (self) {
                    self = false;
                    if (!(g_p1k1Down || g_p1k2Down)) pl->m_player1->releaseButton(PlayerButton::Jump);
                }
            }
            return ListenerResult::Stop;
        }

        // --- Player 2 ---
        if (isP2K1 || isP2K2) {
            if (data.action == KeyboardInputData::Action::Repeat) return ListenerResult::Stop;

            PlayerObject* target = (pl->m_levelSettings->m_twoPlayerMode && pl->m_player2) ? pl->m_player2 : pl->m_player1;
            bool& self = isP2K1 ? g_p2k1Down : g_p2k2Down;
            bool wasHeld = g_p2k1Down || g_p2k2Down;

            if (data.action == KeyboardInputData::Action::Press) {
                if (!self) {
                    self = true;
                    if (!wasHeld && target) target->pushButton(PlayerButton::Jump);
                }
            } else if (data.action == KeyboardInputData::Action::Release) {
                if (self) {
                    self = false;
                    if (!(g_p2k1Down || g_p2k2Down) && target) target->releaseButton(PlayerButton::Jump);
                }
            }
            return ListenerResult::Stop;
        }

        // --- Blokir Tombol Vanilla ---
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
