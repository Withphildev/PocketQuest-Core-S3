#include <Arduino.h>
#include <CoreS3SDK.h>
#include <RouteTransaction.h>

#include "NvsSnapshots.h"
#include "QuestPortal.h"

namespace {

using cores3::Button;

constexpr std::uint16_t background = 0x1105;
constexpr std::uint16_t panel = 0x2268;
constexpr std::uint16_t accent = 0xB6CB;
constexpr int itemTop = 89;
constexpr int itemStride = 34;

cores3::Device device;
M5Canvas canvas(&device.display());
pq::Game game;
NvsSnapshots storage;
pq::SaveStore saves(storage);
pq::RouteTransaction commands;
QuestPortal portal;
bool canvasReady = false;
bool showConnection = true;
bool saveReady = false;
int selectedSlot = 0;
std::uint32_t lastCommandAt = 0;

std::uint64_t deviceSeed(std::uint64_t chipId) {
    auto seed = chipId ^ 0x504f434b45545131ULL;
    seed = (seed ^ (seed >> 30)) * 0xbf58476d1ce4e5b9ULL;
    seed = (seed ^ (seed >> 27)) * 0x94d049bb133111ebULL;
    seed ^= seed >> 31;
    return seed ? seed : 1;
}

bool writable() {
    return saveReady && saves.writable() && !commands.halted();
}

void publishHero() {
    portal.updateHero(game.state(), saveReady ? &game.state() : nullptr,
                      writable() ? "SAVED" : "SAVE UNAVAILABLE", writable(), !writable(), saves.sequence());
}

void openSave() {
    if (!storage.begin()) return;
    pq::State restored;
    switch (saves.load(restored)) {
        case pq::LoadResult::Loaded:
            saveReady = game.restore(restored, millis());
            break;
        case pq::LoadResult::NewGame:
            saveReady = saves.save(game.state());
            break;
        default:
            break;
    }
}

int browserCommand(std::uint64_t revision, std::uint8_t command, std::uint8_t target) {
    if (!writable()) return 503;
    const auto& route = game.state().route;
    const bool retry = route.lastBase == revision && route.lastCommand == command && route.lastTarget == target;
    const auto now = millis();
    if (!retry && lastCommandAt && now - lastCommandAt < 350) return 429;

    switch (commands.apply(game, saves, revision, static_cast<pq::RouteCommand>(command), target, now)) {
        case pq::RouteCommit::Applied:
            lastCommandAt = now;
            publishHero();
            return 200;
        case pq::RouteCommit::Duplicate: return 200;
        case pq::RouteCommit::Conflict: return 409;
        case pq::RouteCommit::Invalid: return 422;
        case pq::RouteCommit::Busy: return 423;
        case pq::RouteCommit::StorageError:
            publishHero();
            return 503;
    }
    return 503;
}

void drawConnection(lgfx::LGFXBase& screen) {
    screen.setFont(&fonts::Font4);
    screen.drawString("PocketQuest Core S3", 14, 13);
    screen.setFont(&fonts::Font2);
    if (!portal.ready()) {
        screen.drawString("Hotspot unavailable. Restart to retry.", 15, 70);
        return;
    }
    screen.drawString("Join the CoreS3 hotspot", 14, 59);
    screen.drawString(portal.ssid().c_str(), 14, 82);
    screen.drawString("Password", 14, 113);
    screen.drawString(portal.password().c_str(), 14, 134);
    screen.drawString("Open http://192.168.4.1/play", 14, 169);
    screen.drawString("START or tap here for inventory", 14, 215);
}

const char* objective(const pq::State& state) {
    switch (state.route.phase) {
        case pq::RoutePhase::Battle: return "Choose your next turn in the browser.";
        case pq::RoutePhase::Victory: return "Victory. Continue in the browser.";
        case pq::RoutePhase::Defeat: return "Return to Oakwood in the browser.";
        case pq::RoutePhase::Escape: return "Resume the journey in the browser.";
        case pq::RoutePhase::Explore: break;
    }
    if (!state.journey.mode) return "Rest in Oakwood or head out.";
    if (state.journey.mode == 2) return "Follow the road back to Oakwood.";
    return state.route.cleared ? "Continue down the woodland road." : "Explore the woodland road.";
}

void drawInventory(lgfx::LGFXBase& screen) {
    const auto& state = game.state();
    screen.setFont(&fonts::Font4);
    screen.drawString("Inventory", 14, 11);
    screen.setFont(&fonts::Font2);
    char vitals[72];
    snprintf(vitals, sizeof(vitals), "Lv %u   XP %lu   HP %u/%u   Focus %u/3",
             static_cast<unsigned>(state.level), static_cast<unsigned long>(state.xp),
             static_cast<unsigned>(state.route.hp), static_cast<unsigned>(pq::routeMaxHp(state.level)),
             static_cast<unsigned>(state.route.focus));
    screen.drawString(vitals, 14, 46);
    char pouch[32];
    snprintf(pouch, sizeof(pouch), "Potion pouch  %u/2", static_cast<unsigned>(state.route.potions));
    screen.drawString(pouch, 14, 68);

    for (int slot = 0; slot < 2; ++slot) {
        const int y = itemTop + itemStride * slot;
        screen.fillRoundRect(11, y, 298, 30, 5, panel);
        if (slot == selectedSlot) screen.drawRoundRect(11, y, 298, 30, 5, accent);
        screen.drawString(slot < state.route.potions ? "Healing potion" : "Empty slot", 22, y + 6);
    }

    screen.drawString(selectedSlot < state.route.potions ? "Use in browser combat to restore 18 HP." :
                      "Rest in Oakwood to refill your pouch.", 14, 163);
    screen.setTextColor(writable() ? accent : TFT_ORANGE);
    screen.drawString(writable() ? objective(state) : "Save unavailable. Progress paused.", 14, 184);
    screen.setTextColor(TFT_WHITE);
    screen.drawString("UP / DOWN: select    START: Wi-Fi", 14, 215);
}

void draw() {
    auto& display = device.display();
    lgfx::LGFXBase& screen = canvasReady ? static_cast<lgfx::LGFXBase&>(canvas) : display;
    screen.fillScreen(background);
    screen.setTextColor(TFT_WHITE);
    if (showConnection) drawConnection(screen);
    else drawInventory(screen);
    if (canvasReady) canvas.pushSprite(0, 0);
}

bool updateControls() {
    const auto& buttons = device.gamepad();
    const auto& touch = device.touch();
    const bool tapped = touch.isEnabled() && touch.getCount() && touch.getDetail().wasClicked();
    const int tapY = tapped ? touch.getDetail().y : -1;

    if (buttons.pressed(Button::Start) || tapY >= 207) {
        showConnection = !showConnection;
        return true;
    }
    if (showConnection) return false;

    int next = selectedSlot;
    if (buttons.pressed(Button::Up)) next = 0;
    else if (buttons.pressed(Button::Down)) next = 1;
    else if (tapY >= itemTop && tapY < itemTop + 2 * itemStride) next = (tapY - itemTop) / itemStride;
    if (next == selectedSlot) return false;
    selectedSlot = next;
    return true;
}

}  // namespace

void setup() {
    Serial.begin(115200);
    Serial.setTxTimeoutMs(2);
    device.begin();
    canvas.setPsram(true);
    canvas.setColorDepth(16);
    canvasReady = canvas.createSprite(320, 240) != nullptr;
    game = pq::Game(deviceSeed(ESP.getEfuseMac()));
    openSave();

    portal.routeHandlers([](const char* token, const char* error) {
        return pq::routeStatusJson(game.state(), saves.sequence(), token, writable(), saveReady,
                                   !writable() && !*error ? "Save unavailable. Restart to recover." : error);
    }, browserCommand);
    publishHero();
    portal.begin();
    draw();
    Serial.printf("PocketQuest companion ready. Hotspot: %s; save: %s; revision %llu\n",
                  portal.ready() ? "ready" : "unavailable",
                  writable() ? "ready" : "unavailable",
                  static_cast<unsigned long long>(game.state().revision));
}

void loop() {
    const auto revision = game.state().revision;
    const auto couldSave = writable();
    portal.loop();
    device.update();
    const bool controlsChanged = updateControls();
    if (controlsChanged || (!showConnection && (revision != game.state().revision || couldSave != writable()))) {
        draw();
    }
    delay(2);
}
