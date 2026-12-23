// Auto updater: checks the latest GitHub release of XDBOT_UPDATE_REPO and
// replaces the installed .geode. Geode loads the new version on next launch.
//
// XDBOT_UPDATE_REPO ("owner/repo") is set by CMake. Builds without it never
// contact the network.

#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/web.hpp>
#include <asp/fs.hpp>

using namespace geode::prelude;

#ifdef XDBOT_UPDATE_REPO

namespace {

const std::string RELEASE_URL =
    "https://github.com/" XDBOT_UPDATE_REPO "/releases/latest/download/";

Result<> install(ByteVector const& data, VersionInfo const& expected) {
    auto mod = Mod::get();

    // Validate a temporary copy first, so that a truncated or wrong download
    // can never replace a working install
    auto tempPath = mod->getSaveDir() / "update.geode";
    if (auto res = file::writeBinary(tempPath, data); !res)
        return Err(fmt::format("could not write download: {}", res.unwrapErr()));

    auto check = [&]() -> Result<> {
        auto meta = ModMetadata::createFromGeodeFile(tempPath);
        if (std::string_view(meta.getID().c_str()) != std::string_view(mod->getID().c_str()))
            return Err("downloaded package is not this mod");
        if (!(meta.getVersion() == expected))
            return Err("downloaded package has an unexpected version");
        // Needs another GD or Geode version: keep what works
        GEODE_UNWRAP(meta.checkTargetVersions());
        return Ok();
    }();
    (void)asp::fs::remove(tempPath);
    GEODE_UNWRAP(check);

    if (auto res = file::writeBinarySafe(mod->getPackagePath(), data); !res)
        return Err(fmt::format("could not replace package: {}", res.unwrapErr()));
    return Ok();
}

void download(VersionInfo version) {
    async::spawn(
        web::WebRequest().timeout(asp::Duration::fromSecs(180)).get(RELEASE_URL + "zilko.xdbot.geode"),
        [version](web::WebResponse response) {
            if (!response.ok()) {
                log::warn("Updater: download failed with code {}", response.code());
                return;
            }
            if (auto res = install(response.data(), version); !res) {
                log::warn("Updater: {}", res.unwrapErr());
                return;
            }
            log::info("Updater: installed {}", version.toVString());
            Notification::create(
                fmt::format("xdBot {} installed, restart the game", version.toVString()),
                NotificationIcon::Success, 4.f
            )->show();
        }
    );
}

void checkForUpdates() {
    async::spawn(
        web::WebRequest().timeout(asp::Duration::fromSecs(20)).get(RELEASE_URL + "update.json"),
        [](web::WebResponse response) {
            if (!response.ok()) {
                log::info("Updater: check failed with code {}", response.code());
                return;
            }
            auto json = response.json();
            if (!json) return;
            auto text = json.unwrap()["version"].asString();
            if (!text) return;
            auto version = VersionInfo::parse(text.unwrap());
            if (!version) return;

            if (version.unwrap() > Mod::get()->getVersion())
                download(version.unwrap());
        }
    );
}

} // namespace

class $modify(UpdaterMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        // Once per launch
        static bool checked = false;
        if (!checked && Mod::get()->getSettingValue<bool>("auto_update")) {
            checked = true;
            checkForUpdates();
        }
        return true;
    }
};

#endif
