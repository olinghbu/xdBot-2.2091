// Makes xdBot count as a cheat in the cheat indicators of other mods.
//
//  - Eclipse Menu: registered through its API.
//  - QOLMod and Mega Hack: they have no public API for this, so their
//    indicators are turned red while an xdBot cheat is, or was, active in the
//    current attempt.

#include "../includes.hpp"

#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <eclipse.eclipse-menu/include/modules.hpp>

#include <optional>
#include <string_view>
#include <typeinfo>

namespace {

struct Cheat {
    char const* name;
    bool (*isActive)();
};

bool speedhackActive() {
    auto& g = Global::get();
    if (!g.speedhackEnabled) return false;
    auto value = geode::utils::numFromString<float>(
        g.mod->getSavedValue<std::string>("macro_speedhack")).unwrapOr(1.f);
    return value != 0.f && value != 1.f;
}

bool noclipActive() {
    auto mod = Mod::get();
    return mod->getSavedValue<bool>("macro_noclip")
        && (mod->getSavedValue<bool>("macro_noclip_p1") || mod->getSavedValue<bool>("macro_noclip_p2"));
}

bool autoclickerActive() {
    auto& g = Global::get();
    return g.autoclicker && (g.autoclickerP1 || g.autoclickerP2);
}

const Cheat CHEATS[] = {
    { "xdBot: Macro Playback", +[] { return Global::get().state == state::playing; } },
    { "xdBot: Noclip", &noclipActive },
    { "xdBot: Speedhack", &speedhackActive },
    { "xdBot: Frame Stepper", +[] { return Global::get().frameStepper; } },
    { "xdBot: TPS Bypass", +[] { return Global::get().tpsEnabled && Global::get().tps != 240.f; } },
    { "xdBot: Auto Clicker", &autoclickerActive },
    { "xdBot: Show Trajectory", +[] { return Global::get().showTrajectory; } },
    { "xdBot: Layout Mode", +[] { return Global::get().layoutMode; } },
    { "xdBot: Coin Finder", +[] { return Global::get().coinFinder; } },
    { "xdBot: Custom Seed", +[] { return Global::get().seedEnabled; } },
    { "xdBot: Disable Shaders", +[] { return Global::get().disableShaders; } },
};

bool anyActive() {
    for (auto const& cheat : CHEATS)
        if (cheat.isActive()) return true;
    return false;
}

constexpr ccColor3B RED = { 255, 0, 0 };

struct Indicator {
    WeakRef<CCNode> node;
    // Only for indicators that may not set their own color every frame
    std::optional<ccColor3B> original;
};

bool s_cheatedInAttempt = false;
int s_framesUntilScan = 0;
std::vector<Indicator> s_indicators;

void add(CCNode* node, bool keepOriginal) {
    auto rgba = typeinfo_cast<CCRGBAProtocol*>(node);
    if (!rgba) return;
    for (auto& known : s_indicators)
        if (known.node.lock().data() == node) return;
    s_indicators.push_back({
        WeakRef<CCNode>(node),
        keepOriginal ? std::optional<ccColor3B>(rgba->getColor()) : std::nullopt
    });
}

bool isQOLModIndicatorColor(ccColor3B const& color) {
    return color == ccc3(0, 255, 0) || color == ccc3(0, 133, 55) || color == RED;
}

bool hasMegaHackID(CCNode* node) {
    return std::string(node->getID()).starts_with("absolllute.megahack/");
}

void scan(CCNode* node, bool qolmod, bool megahack) {
    if (!node) return;

    if (qolmod && node->getChildrenCount() > 0) {
        std::string_view type = typeid(*node).name();
        auto child = static_cast<CCNode*>(node->getChildren()->objectAtIndex(0));
        if (type.find("CheatIndicator") != std::string_view::npos) {
            add(child, false);
        }
        else if (type.find("TextLabelNode") != std::string_view::npos) {
            // Any QOLMod label can be made to follow the indicator color
            auto rgba = typeinfo_cast<CCRGBAProtocol*>(child);
            if (rgba && isQOLModIndicatorColor(rgba->getColor())) add(child, false);
        }
    }

    if (megahack && hasMegaHackID(node)
        && std::string(node->getID()).find("cheat") != std::string::npos) {
        add(node, true);
        for (auto child : CCArrayExt<CCNode*>(node->getChildren())) add(child, true);
    }

    for (auto child : CCArrayExt<CCNode*>(node->getChildren())) scan(child, qolmod, megahack);
}

void updateIndicators() {
    static bool qolmod = Loader::get()->isModLoaded("thesillydoggo.qolmod");
    static bool megahack = Loader::get()->isModLoaded("absolllute.megahack");
    if (!qolmod && !megahack) return;

    auto pl = PlayLayer::get();
    if (!pl) {
        s_indicators.clear();
        s_cheatedInAttempt = false;
        s_framesUntilScan = 0;
        return;
    }

    if (!pl->m_isPaused && anyActive()) s_cheatedInAttempt = true;

    if (--s_framesUntilScan <= 0) {
        s_framesUntilScan = 30;
        std::erase_if(s_indicators, [](Indicator& i) { return !i.node.lock(); });
        // Not the whole PlayLayer: it holds every object of the level
        scan(pl->m_uiLayer, qolmod, megahack);
        scan(pl->getChildByType<EndLevelLayer>(0), qolmod, megahack);
        if (megahack) {
            for (auto child : CCArrayExt<CCNode*>(pl->getChildren()))
                if (child != pl->m_uiLayer && hasMegaHackID(child)) scan(child, false, true);
        }
    }

    for (auto& indicator : s_indicators) {
        auto node = indicator.node.lock();
        if (!node) continue;
        auto rgba = typeinfo_cast<CCRGBAProtocol*>(node.data());
        if (!rgba) continue;

        bool isRed = rgba->getColor() == RED;
        if (s_cheatedInAttempt) {
            if (isRed) continue;
            if (indicator.original) indicator.original = rgba->getColor();
            rgba->setColor(RED);
        }
        else if (indicator.original && isRed) {
            rgba->setColor(*indicator.original);
        }
    }
}

} // namespace

$on_game(Loaded) {
    // Does nothing if Eclipse Menu isn't installed
    for (auto const& cheat : CHEATS)
        eclipse::modules::registerCheat(cheat.name, cheat.isActive);
}

class $modify(IndicatorScheduler, CCScheduler) {
    void update(float dt) {
        CCScheduler::update(dt);
        // After the other mods have set their own colors
        updateIndicators();
    }
};

class $modify(IndicatorPlayLayer, PlayLayer) {
    void resetLevel() {
        PlayLayer::resetLevel();
        s_cheatedInAttempt = false;
    }
};
