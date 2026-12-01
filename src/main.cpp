#include <Geode/Geode.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <algorithm>
#include <cctype>
#include <sstream>

using namespace geode::prelude;

namespace {
    std::string toLower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
        return s;
    }

    // First node whose ID mentions "death" (Death Tracker's endscreen button), depth-first.
    CCNode* findDeathButton(CCNode* node, int depth = 0) {
        if (!node || depth > 6) return nullptr;
        if (toLower(node->getID()).find("death") != std::string::npos && typeinfo_cast<CCMenuItem*>(node)) return node;
        if (!node->getChildren()) return nullptr;
        for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
            if (auto found = findDeathButton(child, depth + 1)) return found;
        }
        return nullptr;
    }

    std::string fmtTime(int sec) {
        if (sec < 60) return fmt::format("{}s", sec);
        if (sec < 3600) return fmt::format("{}m {}s", sec / 60, sec % 60);
        return fmt::format("{}h {}m {}s", sec / 3600, sec / 60 % 60, sec % 60);
    }

    // GD stores progresses either as deltas (sum = best %) or absolute values.
    std::string progresses(std::string const& raw, int best) {
        std::vector<int> vals;
        std::stringstream ss(raw);
        std::string tok;
        while (std::getline(ss, tok, ',')) {
            if (tok.empty()) continue;
            char* end = nullptr;
            long v = std::strtol(tok.c_str(), &end, 10);
            if (end != tok.c_str()) vals.push_back(static_cast<int>(v));
        }
        if (vals.empty()) return "";
        int sum = 0;
        for (int v : vals) sum += v;
        bool deltas = sum == best || (sum <= 100 && !std::is_sorted(vals.begin(), vals.end()));
        std::string out;
        int acc = 0;
        for (int v : vals) {
            acc = deltas ? acc + v : v;
            out += fmt::format("{}% ", acc);
        }
        if (!out.empty()) out.pop_back();
        return out;
    }

    void showStats(GJGameLevel* level) {
        if (!level) return;
        int best = level->m_normalPercent.value();
        std::string body = fmt::format(
            "<cg>Total Attempts</c>: {}\n"
            "<cl>Total Jumps</c>: {}\n",
            level->m_attempts.value(), level->m_jumps.value()
        );
        if (level->m_levelLength != 5) {
            body += fmt::format(
                "<cy>Clicks (best att.)</c>: {}\n"
                "<cr>Time (best att.)</c>: {}\n"
                "<cp>Normal</c>: {}%\n"
                "<co>Practice</c>: {}%",
                level->m_clicks.value(), fmtTime(level->m_attemptTime.value()), best, level->m_practicePercent
            );
            auto prog = progresses(std::string(level->m_personalBests), best);
            if (!prog.empty()) body += "\n\n<cy>Progresses</c>: " + prog;
        }
        FLAlertLayer::create(nullptr, std::string(level->m_levelName).c_str(), body, "OK", nullptr, 420.f)->show();
    }
}

class $modify(ESEndLevelLayer, EndLevelLayer) {
    struct Fields {
        CCMenu* menu = nullptr;
        CCMenuItemSpriteExtra* button = nullptr;
    };

    void customSetup() {
        EndLevelLayer::customSetup();

        auto spr = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
        spr->setScale(1.1f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ESEndLevelLayer::onStats));
        btn->setID("level-stats-button"_spr);

        auto menu = CCMenu::create();
        menu->setID("level-stats-menu"_spr);
        menu->setPosition({0.f, 0.f});
        menu->addChild(btn);
        this->addChild(menu, 100);
        m_fields->menu = menu;
        m_fields->button = btn;
        this->placeButton();
        handleTouchPriority(this);
    }

    void showLayer(bool instant) {
        EndLevelLayer::showLayer(instant);
        // other mods may add their buttons during/after this; reposition next frame
        this->runAction(CCSequence::create(
            CCDelayTime::create(0.f),
            CallFuncExt::create([this] { this->placeButton(); }),
            nullptr
        ));
        if (Mod::get()->getSettingValue<bool>("auto-open")) {
            float delay = static_cast<float>(Mod::get()->getSettingValue<double>("auto-open-delay"));
            this->runAction(CCSequence::create(
                CCDelayTime::create(delay),
                CallFuncExt::create([this] { this->onStats(nullptr); }),
                nullptr
            ));
        }
    }

    void placeButton() {
        auto btn = m_fields->button;
        if (!btn) return;
        auto win = CCDirector::get()->getWinSize();
        CCPoint pos = {win.width - 19.f, win.height - 82.f}; // under the top-right skull slot

        if (auto death = findDeathButton(this)) {
            if (auto parent = death->getParent()) {
                auto world = parent->convertToWorldSpace(death->getPosition());
                auto size = death->getScaledContentSize();
                pos = CCPoint(world.x, world.y - size.height / 2.f - btn->getScaledContentSize().height / 2.f - 4.f);
            }
        }
        pos.x += static_cast<float>(Mod::get()->getSettingValue<double>("offset-x"));
        pos.y += static_cast<float>(Mod::get()->getSettingValue<double>("offset-y"));
        btn->setPosition(m_fields->menu->convertToNodeSpace(pos));
    }

    void onStats(CCObject*) {
        if (!m_playLayer) return;
        showStats(m_playLayer->m_level);
    }
};
