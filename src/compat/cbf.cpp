// Click Between Frames compatibility.
//
// Macros store one input per physics step, so inputs in the middle of a step
// can't be recorded. While a macro is recording or playing, CBF is switched to
// "Click on Steps" (240 TPS precision, vanilla physics) and its settings are
// put back afterwards.

#include "../includes.hpp"

#include <Geode/modify/CCScheduler.hpp>

namespace {

constexpr auto RESTORE_KEY = "cbf_restore";

enum class Mode { Untouched, OnSteps, Disabled };

Mode s_mode = Mode::Untouched;

Mod* getCBF() {
    return Loader::get()->getLoadedMod("syzzi.click_between_frames");
}

Mode wantedMode() {
    auto& g = Global::get();
    if (g.state == state::none) return Mode::Untouched;
    // "Click on Steps" assumes 240 steps per second
    if (g.tpsEnabled && g.tps != 240.f) return Mode::Disabled;
    return Mode::OnSteps;
}

// Saved values survive a restart, in case the game closes before restoring
void restore(Mod* cbf) {
    auto saved = Mod::get()->getSavedValue<matjson::Value>(RESTORE_KEY);
    if (saved.isObject()) {
        for (auto const& [key, value] : saved)
            cbf->setSettingValue<bool>(key, value.asBool().unwrapOr(false));
    }
    Mod::get()->setSavedValue(RESTORE_KEY, matjson::Value::object());
}

void apply(Mod* cbf, Mode mode) {
    auto saved = matjson::Value::object();
    auto change = [&](std::string const& key, bool value) {
        if (!cbf->hasSetting(key)) return;
        bool old = cbf->getSettingValue<bool>(key);
        if (old == value) return;
        saved[key] = old;
        cbf->setSettingValue<bool>(key, value);
    };

    change("physics-bypass", false);
    if (mode == Mode::OnSteps && cbf->hasSetting("click-on-steps"))
        change("click-on-steps", true);
    else
        change("soft-toggle", true);

    Mod::get()->setSavedValue(RESTORE_KEY, saved);
}

void sync() {
    auto wanted = wantedMode();
    if (wanted == s_mode) return;

    if (auto cbf = getCBF()) {
        if (s_mode != Mode::Untouched) restore(cbf);
        if (wanted != Mode::Untouched) apply(cbf, wanted);
    }
    s_mode = wanted;
}

} // namespace

$on_game(Loaded) {
    if (auto cbf = getCBF()) restore(cbf);
}

class $modify(CBFScheduler, CCScheduler) {
    void update(float dt) {
        // Before the game updates, so that a step never runs in the wrong mode
        sync();
        CCScheduler::update(dt);
    }
};
