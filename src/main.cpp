#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <random>

using namespace geode::prelude;

// Loai tieng, chon theo ten file: hardclick_1.wav, click_1.wav, softrelease_2.ogg...
// Nguong thoi gian lay tu ZCB Live (public domain) cua zeozeozeo
static std::map<std::string, std::vector<FMOD::Sound*>> g_sounds;
static double g_last[2] = {0.0, 0.0};
static bool g_down[2] = {false, false};
static std::mt19937 g_rng{std::random_device{}()};

static void loadSounds() {
    static bool loaded = false;
    if (loaded) return;
    loaded = true;
    auto system = FMODAudioEngine::sharedEngine()->m_system;
    auto files = utils::file::readDirectory(Mod::get()->getResourcesDir());
    if (!files) return;
    for (auto& file : files.unwrap()) {
        // chi build cho dien thoai nen dung string() la du
        auto fileName = file.filename();   // co the rong
        if (!fileName) continue;
        auto name = fileName->string();
        auto split = name.find('_');
        if (split == std::string::npos) continue;
        FMOD::Sound* sound = nullptr;
        auto path = file.string();
        if (system->createSound(path.c_str(), FMOD_DEFAULT, nullptr, &sound) == FMOD_OK) {
            g_sounds[name.substr(0, split)].push_back(sound);
        }
    }
}

static FMOD::Sound* pick(bool press, double gap) {
    std::string kind = press ? "click" : "release";
    std::string prefix = gap > 2.0 ? "hard" : gap > 0.15 ? "" : gap > 0.025 ? "soft" : "micro";
    // khong co loai do thi dung loai thuong
    auto* list = &g_sounds[prefix + kind];
    if (list->empty()) list = &g_sounds[kind];
    if (list->empty()) return nullptr;
    return (*list)[g_rng() % list->size()];
}

static void playClick(int player, bool press, double now) {
    auto sound = pick(press, now - g_last[player]);
    g_last[player] = now;
    if (!sound) return;
    auto system = FMODAudioEngine::sharedEngine()->m_system;
    FMOD::Channel* channel = nullptr;
    if (system->playSound(sound, nullptr, true, &channel) != FMOD_OK || !channel) return;
    float range = Mod::get()->getSettingValue<double>("pitch");
    std::uniform_real_distribution<float> dist(1.f - range, 1.f + range);
    channel->setPitch(dist(g_rng));
    channel->setVolume(Mod::get()->getSettingValue<double>("volume"));
    channel->setPaused(false);
}

class $modify(GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
        if (button != 1 || !PlayLayer::get()) return;
        int i = isPlayer1 ? 0 : 1;
        if (g_down[i] == down) return;
        g_down[i] = down;
        if (Mod::get()->getSettingValue<bool>("enabled")) {
            playClick(i, down, m_gameState.m_levelTime);
        }
    }
};

class $modify(PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        loadSounds();
        return PlayLayer::init(level, dontCreateObjects);
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        g_last[0] = g_last[1] = -10.0;
        g_down[0] = g_down[1] = false;
    }
};
