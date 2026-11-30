/**
 * @file Hud.cpp
 * @brief Implements start menu and play sidebar (bitmap text).
 */
#include "Hud.h"
#include "SimpleText.h"

#include <algorithm>
#include <cctype>
#include <cmath>

#include "../Critter/CritterFactory.h"
#include "../Tower/AreaDamageTower.h"
#include "../Tower/DirectDamageTower.h"
#include "../Tower/SlowingTower.h"
#include "../Tower/SniperTower.h"
#include "CritterView.h"
#include "TowerView.h"

namespace {

bool contains(const sf::FloatRect& r, sf::Vector2f p) {
    return r.width > 0.f && r.height > 0.f && r.contains(p);
}

sf::FloatRect makeRect(float x, float y, float w, float h) {
    return sf::FloatRect(x, y, w, h);
}

/** @return value with one decimal, e.g. "2.5" (std::to_string would give "2.500000"). */
std::string oneDecimal(float value) {
    const int tenths = static_cast<int>(std::lround(value * 10.f));
    return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10);
}

/** @brief What the shop shows for one tower kind. */
struct ShopItem {
    ShopSelection kind;  ///< The tower kind.
    const char* name;    ///< Name in the shop (bitmap-font characters only).
    const char* line1;   ///< What it does, first line.
    const char* line2;   ///< What it does, second line.
};

/** @return Every tower kind the shop sells, cheapest first. */
const std::vector<ShopItem>& shopItems() {
    static const std::vector<ShopItem> items = {
        {ShopSelection::Direct, "DIRECT", "ONE TARGET", "+50% VS ARMORED"},
        {ShopSelection::Slow,   "SLOW",   "LIGHT DAMAGE AND", "SLOWS THE TARGET"},
        {ShopSelection::Area,   "AREA",   "HITS EVERY CRITTER", "NEAR THE TARGET"},
        {ShopSelection::Sniper, "SNIPER", "VERY LONG RANGE", "X2 DAMAGE VS BOSS"},
    };
    return items;
}

/** @return The shop entry for a tower kind (the first one for None). */
const ShopItem& shopItem(ShopSelection kind) {
    for (const ShopItem& item : shopItems()) {
        if (item.kind == kind) {
            return item;
        }
    }
    return shopItems().front();
}

/** @return How many critters of a kind the plan has. */
int countOf(const WavePlan& plan, CritterKind kind) {
    switch (kind) {
        case CritterKind::Normal:  return plan.normal;
        case CritterKind::Armored: return plan.armored;
        case CritterKind::Fast:    return plan.fast;
        case CritterKind::Boss:    return plan.boss;
    }
    return 0;
}

/** @brief Draws a section title with a thin line under it. */
void drawSectionTitle(sf::RenderWindow& window, const std::string& title, float x, float y,
                      float width) {
    SimpleText::draw(window, title, x, y, 1.6f, sf::Color(160, 175, 195));
    sf::RectangleShape line(sf::Vector2f(width, 1.f));
    line.setPosition(x, y + 15.f);
    line.setFillColor(sf::Color(55, 75, 100));
    window.draw(line);
}

} // namespace

void Hud::setMapSize(int rows, int cols) {
    mapRows = rows;
    mapCols = cols;
}

int Hud::getMapRows() const { return mapRows; }
int Hud::getMapCols() const { return mapCols; }

void Hud::setMapChoices(const std::vector<std::string>& names) {
    mapChoices.assign(1, "RANDOM");
    mapChoices.insert(mapChoices.end(), names.begin(), names.end());
    mapChoice = 0;
}

int Hud::getMapChoice() const { return mapChoice; }

void Hud::setMapChoice(int choice) {
    if (choice >= 0 && choice < static_cast<int>(mapChoices.size())) {
        mapChoice = choice;
    }
}

void Hud::setGold(int g) { gold = g; }
int Hud::getGold() const { return gold; }

void Hud::resetHealth() { healthHalves = kStartHearts * 2; }

void Hud::addHeart() { healthHalves = std::min(healthHalves + 2, kMaxHearts * 2); }

void Hud::loseHalfHearts(int escapes) {
    if (escapes <= 0) {
        return;
    }
    healthHalves = std::max(0, healthHalves - escapes);
}

int Hud::getHealthHalves() const { return healthHalves; }
bool Hud::isDefeated() const { return healthHalves <= 0; }

ShopSelection Hud::getShopSelection() const { return shopSelection; }
void Hud::clearShopSelection() { shopSelection = ShopSelection::None; }

void Hud::setWaveInfo(int w, int left, bool inProgress) {
    wave = w;
    crittersLeft = left;
    waveInProgress = inProgress;
}

bool Hud::crittersCanOverlap() const { return critterOverlap; }
void Hud::setCrittersCanOverlap(bool allow) { critterOverlap = allow; }

bool Hud::wantsFullscreen() const { return fullscreenPreferred; }
void Hud::setWantsFullscreen(bool on) { fullscreenPreferred = on; }

std::unique_ptr<Tower> Hud::createTower(ShopSelection item, int row, int col) {
    switch (item) {
        case ShopSelection::Direct: return std::make_unique<DirectDamageTower>(row, col);
        case ShopSelection::Area:   return std::make_unique<AreaDamageTower>(row, col);
        case ShopSelection::Slow:   return std::make_unique<SlowingTower>(row, col);
        case ShopSelection::Sniper: return std::make_unique<SniperTower>(row, col);
        case ShopSelection::None:   break;
    }
    return nullptr;
}

int Hud::priceOf(ShopSelection item) {
    // The price is the tower's own buy cost, so the two can never disagree.
    const std::unique_ptr<Tower> sample = createTower(item, 0, 0);
    return sample ? sample->getBuyCost() : 0;
}

int Hud::effectPrice(const std::string& tag) {
    if (tag == "SPLASH") return 80;
    if (tag == "BURN") return 100;
    if (tag == "FREEZE") return 90;
    return 0;
}

void Hud::setMousePosition(sf::Vector2f pos) { mousePos = pos; }

bool Hud::scrollShop(sf::Vector2f pos, float delta) {
    if (!contains(shopListArea, pos)) {
        return false;
    }
    shopScroll = std::clamp(shopScroll - delta * 28.f, 0.f, shopMaxScroll);
    return true;
}

void Hud::drawLabel(sf::RenderWindow& window, const std::string& text,
                    float x, float y, float scale, sf::Color color) const {
    SimpleText::draw(window, text, x, y, scale, color);
}

void Hud::drawHeart(sf::RenderWindow& window, float x, float y, float scale, int halves) const {
    // 7x6 bitmap, same block pixels as SimpleText. '#' is part of the heart.
    static const char* rows[6] = {
        ".##.##.",
        "#######",
        "#######",
        ".#####.",
        "..###..",
        "...#...",
    };
    const sf::Color filled(235, 80, 70);
    const sf::Color empty(58, 46, 54);
    sf::RectangleShape pixel(sf::Vector2f(scale, scale));
    for (int row = 0; row < 6; ++row) {
        for (int col = 0; col < 7; ++col) {
            if (rows[row][col] != '#') {
                continue;
            }
            const bool on = halves >= 2 || (halves == 1 && col <= 3);
            pixel.setFillColor(on ? filled : empty);
            pixel.setPosition(x + static_cast<float>(col) * scale,
                              y + static_cast<float>(row) * scale);
            window.draw(pixel);
        }
    }
}

void Hud::drawButton(sf::RenderWindow& window, sf::FloatRect rect,
                     const std::string& label, sf::Color fill, bool active, float scale) const {
    sf::RectangleShape box(sf::Vector2f(rect.width, rect.height));
    box.setPosition(rect.left, rect.top);
    box.setFillColor(fill);
    box.setOutlineThickness(active ? 3.f : 1.5f);
    box.setOutlineColor(active ? sf::Color(255, 220, 80) : sf::Color(30, 35, 45));
    window.draw(box);

    const float textW = static_cast<float>(label.size()) * 6.f * scale;
    const float textH = 7.f * scale;
    const float tx = rect.left + (rect.width - textW) * 0.5f;
    const float ty = rect.top + (rect.height - textH) * 0.5f;
    SimpleText::draw(window, label, tx, ty, scale, sf::Color::White);
}

void Hud::drawStartMenu(sf::RenderWindow& window) const {
    const float w = static_cast<float>(window.getSize().x);
    const float h = static_cast<float>(window.getSize().y);

    sf::RectangleShape bg(sf::Vector2f(w, h));
    bg.setFillColor(sf::Color(18, 24, 32));
    window.draw(bg);

    sf::RectangleShape panel(sf::Vector2f(480.f, 590.f));
    panel.setPosition((w - 480.f) * 0.5f, (h - 590.f) * 0.5f);
    panel.setFillColor(sf::Color(28, 38, 52));
    panel.setOutlineThickness(2.f);
    panel.setOutlineColor(sf::Color(70, 110, 150));
    window.draw(panel);

    const float px = panel.getPosition().x;
    const float py = panel.getPosition().y;

    drawLabel(window, "TOWER DEFENSE", px + 80.f, py + 28.f, 3.f, sf::Color(220, 235, 255));
    drawLabel(window, "CHOOSE A MAP THEN START", px + 71.f, py + 70.f, 2.f,
              sf::Color(160, 175, 195));

    // Map selector: RANDOM, then the hand-built maps. The arrows wrap around.
    drawLabel(window, "MAP", px + 40.f, py + 125.f, 2.f);
    mapPrevBtn = makeRect(px + 110.f, py + 115.f, 44.f, 40.f);
    mapNextBtn = makeRect(px + 392.f, py + 115.f, 44.f, 40.f);
    drawButton(window, mapPrevBtn, "<", sf::Color(50, 70, 95));
    drawButton(window, mapNextBtn, ">", sf::Color(50, 70, 95));
    const std::string& mapName = mapChoices[static_cast<std::size_t>(mapChoice)];
    const float nameWidth = static_cast<float>(mapName.size()) * 6.f * 2.f;  // 6 font pixels per character
    drawLabel(window, mapName, px + 273.f - nameWidth * 0.5f, py + 128.f, 2.f,
              sf::Color(255, 220, 100));

    // Rows and columns only apply to a random map; a hand-built map has its own size.
    if (mapChoice == 0) {
        drawLabel(window, "ROWS", px + 40.f, py + 185.f, 2.f);
        rowsMinus = makeRect(px + 210.f, py + 175.f, 44.f, 40.f);
        rowsPlus = makeRect(px + 350.f, py + 175.f, 44.f, 40.f);
        drawButton(window, rowsMinus, "-", sf::Color(50, 70, 95));
        drawButton(window, rowsPlus, "+", sf::Color(50, 70, 95));
        drawLabel(window, std::to_string(mapRows), px + 280.f, py + 185.f, 2.5f,
                  sf::Color(255, 220, 100));

        drawLabel(window, "COLUMNS", px + 40.f, py + 245.f, 2.f);
        colsMinus = makeRect(px + 210.f, py + 235.f, 44.f, 40.f);
        colsPlus = makeRect(px + 350.f, py + 235.f, 44.f, 40.f);
        drawButton(window, colsMinus, "-", sf::Color(50, 70, 95));
        drawButton(window, colsPlus, "+", sf::Color(50, 70, 95));
        drawLabel(window, std::to_string(mapCols), px + 280.f, py + 245.f, 2.5f,
                  sf::Color(255, 220, 100));
    } else {
        rowsMinus = sf::FloatRect();
        rowsPlus = sf::FloatRect();
        colsMinus = sf::FloatRect();
        colsPlus = sf::FloatRect();
        drawLabel(window, "THIS MAP HAS A FIXED SIZE", px + 120.f, py + 215.f, 1.6f,
                  sf::Color(120, 140, 160));
    }

    fullscreenBtn = makeRect(px + 80.f, py + 300.f, 320.f, 40.f);
    drawButton(window, fullscreenBtn,
               fullscreenPreferred ? "FULLSCREEN ON" : "FULLSCREEN OFF",
               sf::Color(50, 70, 95), fullscreenPreferred);

    // Critters stack on a tile until this is turned off. F11 still toggles fullscreen.
    overlapBtn = makeRect(px + 80.f, py + 348.f, 320.f, 40.f);
    drawButton(window, overlapBtn,
               critterOverlap ? "OVERLAP ON" : "OVERLAP OFF",
               sf::Color(50, 70, 95), critterOverlap);

    startBtn = makeRect(px + 90.f, py + 396.f, 300.f, 52.f);
    drawButton(window, startBtn, "START GAME", sf::Color(40, 130, 90));

    // Opens the editor: a blank map of the chosen size, or a copy of the chosen map.
    mapEditorBtn = makeRect(px + 90.f, py + 458.f, 300.f, 44.f);
    drawButton(window, mapEditorBtn, "MAP EDITOR", sf::Color(40, 100, 120));

    // Opens the screen with every assignment's driver (map rules, observers, patterns).
    demosBtn = makeRect(px + 90.f, py + 510.f, 300.f, 44.f);
    drawButton(window, demosBtn, "DEMOS", sf::Color(50, 70, 95));
}

bool Hud::handleStartClick(sf::Vector2f pos) {
    const int choices = static_cast<int>(mapChoices.size());
    if (contains(mapPrevBtn, pos)) {
        mapChoice = (mapChoice + choices - 1) % choices;
        return false;
    }
    if (contains(mapNextBtn, pos)) {
        mapChoice = (mapChoice + 1) % choices;
        return false;
    }
    if (contains(rowsMinus, pos)) {
        mapRows = std::max(4, mapRows - 1);
        return false;
    }
    if (contains(rowsPlus, pos)) {
        mapRows = std::min(24, mapRows + 1);
        return false;
    }
    if (contains(colsMinus, pos)) {
        mapCols = std::max(4, mapCols - 1);
        return false;
    }
    if (contains(colsPlus, pos)) {
        mapCols = std::min(30, mapCols + 1);
        return false;
    }
    if (contains(fullscreenBtn, pos)) {
        fullscreenPreferred = !fullscreenPreferred;
        return false;
    }
    if (contains(overlapBtn, pos)) {
        critterOverlap = !critterOverlap;
        return false;
    }
    return contains(startBtn, pos);
}

void Hud::drawPlayHud(sf::RenderWindow& window, const Tower* selected,
                      const Critter* critter) const {
    const float w = static_cast<float>(window.getSize().x);
    const float h = static_cast<float>(window.getSize().y);
    const float x = w - kSidebarWidth;
    const float left = x + 14.f;              // inner left edge
    const float fullW = kSidebarWidth - 28.f; // inner width
    const sf::Color label(160, 175, 195);

    sf::RectangleShape side(sf::Vector2f(kSidebarWidth, h));
    side.setPosition(x, 0.f);
    side.setFillColor(sf::Color(22, 28, 38));
    window.draw(side);

    sf::RectangleShape div(sf::Vector2f(2.f, h));
    div.setPosition(x, 0.f);
    div.setFillColor(sf::Color(55, 75, 100));
    window.draw(div);

    // --- Gold, wave and hearts ---
    float y = 12.f;
    drawLabel(window, "GOLD", left + 4.f, y, 1.6f, label);
    drawLabel(window, "$" + std::to_string(gold), left + 4.f, y + 18.f, 3.f,
              sf::Color(255, 210, 70));
    drawLabel(window, "WAVE", left + 150.f, y, 1.6f, label);
    drawLabel(window, std::to_string(wave), left + 150.f, y + 18.f, 3.f,
              sf::Color(230, 120, 230));
    y += 48.f;
    const float heartScale = 3.f;
    const float heartW = 7.f * heartScale;
    // At least kStartHearts slots; more once completed waves have given hearts back.
    const int heartSlots = std::max(kStartHearts, (healthHalves + 1) / 2);
    for (int i = 0; i < heartSlots; ++i) {
        const int have = healthHalves - i * 2;
        const int fill = have >= 2 ? 2 : (have == 1 ? 1 : 0);
        drawHeart(window, left + 4.f + static_cast<float>(i) * (heartW + 6.f), y, heartScale, fill);
    }
    if (waveInProgress) {
        drawLabel(window, std::to_string(crittersLeft) + " LEFT", left + 150.f, y + 2.f, 2.f,
                  sf::Color(230, 120, 230));
    }
    y += 30.f;

    // --- Next wave: one icon per kind, with how many are coming ---
    // The project asks that the player can see the critters of the coming waves.
    const int nextWave = wave + 1;
    const WavePlan plan = CritterFactory::planWave(nextWave);
    drawSectionTitle(window, "NEXT: WAVE " + std::to_string(nextWave), left, y, fullW);
    y += 22.f;
    nextWaveIcons.clear();
    const CritterView critterView;
    float ix = left;
    for (CritterKind kind : {CritterKind::Fast, CritterKind::Normal, CritterKind::Armored,
                             CritterKind::Boss}) {
        const int count = countOf(plan, kind);
        if (count == 0) {
            continue;
        }
        const sf::FloatRect slot(ix, y, 60.f, 30.f);
        nextWaveIcons.emplace_back(kind, slot);
        if (contains(slot, mousePos)) {
            sf::RectangleShape hl(sf::Vector2f(slot.width, slot.height));
            hl.setPosition(slot.left, slot.top);
            hl.setFillColor(sf::Color(45, 58, 78));
            window.draw(hl);
        }
        Critter sample = CritterFactory::createCritter(kind, nextWave);
        sample.setPosition(0.f, 0.f);
        critterView.draw(window, {sample}, 30.f, ix, y);
        drawLabel(window, "X" + std::to_string(count), ix + 31.f, y + 9.f, 1.6f, sf::Color::White);
        ix += 63.f;
    }
    y += 38.f;

    // --- Start Wave (hidden while a wave runs) ---
    if (waveInProgress) {
        startWaveBtn = sf::FloatRect();
    } else {
        startWaveBtn = makeRect(left, y, fullW, 34.f);
        drawButton(window, startWaveBtn, "START WAVE " + std::to_string(nextWave),
                   sf::Color(120, 50, 140));
        y += 42.f;
    }

    // --- Options, at the bottom ---
    const float halfW = (fullW - 8.f) * 0.5f;
    const float optionsTop = h - 12.f - 30.f - 6.f - 30.f;
    newMapBtn = makeRect(left, optionsTop, halfW, 30.f);
    // A random map is replaced by a new one; a hand-built map starts over.
    drawButton(window, newMapBtn, mapChoice == 0 ? "NEW MAP" : "RESTART MAP",
               sf::Color(50, 70, 95), false, 1.6f);
    playFullscreenBtn = makeRect(left + halfW + 8.f, optionsTop, halfW, 30.f);
    drawButton(window, playFullscreenBtn, fullscreenPreferred ? "WINDOWED" : "FULLSCREEN",
               sf::Color(50, 70, 95), false, 1.6f);
    playOverlapBtn = makeRect(left, optionsTop + 36.f, fullW, 30.f);
    drawButton(window, playOverlapBtn,
               critterOverlap ? "CRITTER OVERLAP: ON" : "CRITTER OVERLAP: OFF",
               sf::Color(50, 70, 95), critterOverlap, 1.6f);

    // --- Details area, above the options ---
    const float detailsH = 232.f;
    const float detailsTop = optionsTop - 10.f - detailsH;
    const sf::FloatRect details(left, detailsTop, fullW, detailsH);

    // --- Shop: whatever height is left between Start Wave and the details ---
    drawSectionTitle(window, "SHOP", left, y, fullW);
    y += 22.f;
    drawShop(window, makeRect(left, y, fullW, std::max(40.f, detailsTop - 10.f - y)));

    // The details area shows what the mouse is over first, then what is selected.
    upgradeBtn = sellBtn = targetingBtn = splashBtn = burningBtn = freezingBtn = sf::FloatRect();
    ShopSelection hoveredItem = ShopSelection::None;
    for (const auto& row : shopRows) {
        if (contains(shopListArea, mousePos) && contains(row.second, mousePos)) {
            hoveredItem = row.first;
        }
    }
    const CritterKind* hoveredKind = nullptr;
    for (const auto& icon : nextWaveIcons) {
        if (contains(icon.second, mousePos)) {
            hoveredKind = &icon.first;
        }
    }

    if (hoveredItem != ShopSelection::None) {
        drawShopItemDetails(window, hoveredItem, details);
    } else if (hoveredKind != nullptr) {
        const Critter sample = CritterFactory::createCritter(*hoveredKind, nextWave);
        CritterView::drawCharacteristics(window, sample, details.left, details.top,
                                         details.width, 176.f);
        drawLabel(window, "IN WAVE " + std::to_string(nextWave) + ": " +
                              std::to_string(countOf(plan, *hoveredKind)),
                  details.left + 12.f, details.top + 186.f, 1.6f, label);
    } else if (selected != nullptr) {
        drawTowerDetails(window, *selected, details);
    } else if (critter != nullptr) {
        CritterView::drawCharacteristics(window, *critter, details.left, details.top,
                                         details.width, 176.f);
    } else if (shopSelection != ShopSelection::None) {
        drawShopItemDetails(window, shopSelection, details);
    } else {
        drawSectionTitle(window, "DETAILS", details.left, details.top, details.width);
        const char* hints[] = {"CLICK A TOWER OR A", "CRITTER ON THE MAP,", "OR POINT AT THE SHOP",
                               "OR THE NEXT WAVE", "TO SEE ITS DETAILS."};
        float hy = details.top + 26.f;
        for (const char* hint : hints) {
            drawLabel(window, hint, details.left, hy, 1.6f, sf::Color(110, 125, 145));
            hy += 18.f;
        }
    }
}

void Hud::drawShop(sf::RenderWindow& window, sf::FloatRect area) const {
    shopListArea = area;
    shopRows.clear();
    const float rowH = 52.f;
    const float gap = 6.f;
    const float contentH = static_cast<float>(shopItems().size()) * (rowH + gap) - gap;
    shopMaxScroll = std::max(0.f, contentH - area.height);
    const float scroll = std::clamp(shopScroll, 0.f, shopMaxScroll);
    const bool scrollable = shopMaxScroll > 0.f;
    const float rowW = area.width - (scrollable ? 10.f : 0.f);

    // Rows are drawn through a view the size of the list, so the parts that
    // scroll outside the list are cut off.
    const sf::View previous = window.getView();
    sf::View clip(area);
    const sf::Vector2u size = window.getSize();
    clip.setViewport(sf::FloatRect(area.left / static_cast<float>(size.x),
                                   area.top / static_cast<float>(size.y),
                                   area.width / static_cast<float>(size.x),
                                   area.height / static_cast<float>(size.y)));
    window.setView(clip);

    const TowerView towerView;
    float y = area.top - scroll;
    for (const ShopItem& item : shopItems()) {
        const sf::FloatRect row(area.left, y, rowW, rowH);
        shopRows.emplace_back(item.kind, row);
        const std::unique_ptr<Tower> sample = createTower(item.kind, 0, 0);
        const int price = sample->getBuyCost();
        const bool affordable = gold >= price;
        const bool armed = shopSelection == item.kind;
        const bool hovered = contains(area, mousePos) && contains(row, mousePos);

        sf::RectangleShape box(sf::Vector2f(row.width, row.height));
        box.setPosition(row.left, row.top);
        box.setFillColor(!affordable ? sf::Color(30, 34, 42)
                                     : (hovered ? sf::Color(52, 64, 84) : sf::Color(40, 50, 66)));
        box.setOutlineThickness(armed ? 3.f : 1.f);
        box.setOutlineColor(armed ? sf::Color(255, 220, 80) : sf::Color(60, 78, 100));
        window.draw(box);

        std::vector<std::unique_ptr<Tower>> icon;
        icon.push_back(createTower(item.kind, 0, 0));
        towerView.draw(window, icon, 44.f, row.left + 4.f, row.top + 4.f, -1);

        const sf::Color nameColor = affordable ? sf::Color::White : sf::Color(110, 115, 125);
        const sf::Color statColor = affordable ? sf::Color(170, 185, 200) : sf::Color(95, 100, 110);
        drawLabel(window, item.name, row.left + 54.f, row.top + 9.f, 2.f, nameColor);
        const std::string priceText = "$" + std::to_string(price);
        drawLabel(window, priceText,
                  row.left + row.width - 8.f - static_cast<float>(priceText.size()) * 12.f,
                  row.top + 9.f, 2.f,
                  affordable ? sf::Color(255, 210, 70) : sf::Color(200, 80, 80));
        drawLabel(window,
                  "RNG " + oneDecimal(sample->getRange()) + " POW " +
                      std::to_string(sample->getPower()) + " " +
                      oneDecimal(sample->getFireRate()) + "/S",
                  row.left + 54.f, row.top + 32.f, 1.4f, statColor);
        y += rowH + gap;
    }
    window.setView(previous);

    // Scroll bar: its length shows how much of the list is visible.
    if (scrollable) {
        sf::RectangleShape track(sf::Vector2f(4.f, area.height));
        track.setPosition(area.left + area.width - 4.f, area.top);
        track.setFillColor(sf::Color(40, 50, 66));
        window.draw(track);
        const float thumbH = std::max(16.f, area.height * area.height / contentH);
        const float thumbY = area.top + (area.height - thumbH) * (scroll / shopMaxScroll);
        sf::RectangleShape thumb(sf::Vector2f(4.f, thumbH));
        thumb.setPosition(area.left + area.width - 4.f, thumbY);
        thumb.setFillColor(sf::Color(130, 160, 200));
        window.draw(thumb);
    }
}

void Hud::drawShopItemDetails(sf::RenderWindow& window, ShopSelection item,
                              sf::FloatRect area) const {
    const ShopItem& info = shopItem(item);
    const std::unique_ptr<Tower> sample = createTower(item, 0, 0);
    if (!sample) {
        return;
    }
    const sf::Color label(160, 175, 195);
    drawSectionTitle(window, std::string(info.name) + " TOWER", area.left, area.top, area.width);
    float y = area.top + 24.f;
    const bool affordable = gold >= sample->getBuyCost();
    drawLabel(window, "COST $" + std::to_string(sample->getBuyCost()), area.left, y, 2.f,
              affordable ? sf::Color(255, 210, 70) : sf::Color(200, 80, 80));
    y += 24.f;
    const std::string lines[] = {
        "RANGE: " + oneDecimal(sample->getRange()) + " CELLS",
        "POWER: " + std::to_string(sample->getPower()),
        "FIRE RATE: " + oneDecimal(sample->getFireRate()) + " / S",
        "MAX LEVEL: " + std::to_string(sample->getMaxLevel()),
        "TARGET: " + sample->getStrategy(),
    };
    for (const std::string& line : lines) {
        drawLabel(window, line, area.left, y, 1.6f, sf::Color::White);
        y += 18.f;
    }
    y += 6.f;
    drawLabel(window, info.line1, area.left, y, 1.6f, sf::Color(255, 180, 100));
    drawLabel(window, info.line2, area.left, y + 18.f, 1.6f, sf::Color(255, 180, 100));
    y += 44.f;
    drawLabel(window, affordable ? "CLICK, THEN A GREEN CELL" : "NOT ENOUGH GOLD", area.left, y,
              1.6f, affordable ? label : sf::Color(200, 80, 80));
}

void Hud::drawTowerDetails(sf::RenderWindow& window, const Tower& tower, sf::FloatRect area) const {
    const float left = area.left;
    const float fullW = area.width;
    const sf::Color label(160, 175, 195);
    std::string name = tower.getTypeName();
    std::transform(name.begin(), name.end(), name.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    drawSectionTitle(window,
                     name + " TOWER   LV " + std::to_string(tower.getLevel()) + "/" +
                         std::to_string(tower.getMaxLevel()),
                     left, area.top, fullW);
    float y = area.top + 24.f;
    drawLabel(window,
              "RNG " + oneDecimal(tower.getRange()) + "  POW " + std::to_string(tower.getPower()) +
                  "  FIRE " + oneDecimal(tower.getFireRate()),
              left, y, 1.6f, sf::Color::White);
    y += 20.f;

    // Assignment 3, Part 1: which critter the tower shoots (Strategy pattern).
    drawLabel(window, "TARGET", left, y + 9.f, 1.6f, label);
    targetingBtn = makeRect(left + 66.f, y, fullW - 66.f, 30.f);
    drawButton(window, targetingBtn, targetingName, sf::Color(40, 100, 120), false, 1.6f);
    y += 38.f;

    // Assignment 3, Part 3: special effects added as decorators. A bought
    // effect is greyed out; its price is shown under each button.
    const float thirdW = (fullW - 16.f) / 3.f;
    const char* tags[] = {"SPLASH", "BURN", "FREEZE"};
    const sf::Color colors[] = {sf::Color(150, 75, 20), sf::Color(170, 55, 40),
                                sf::Color(40, 110, 160)};
    sf::FloatRect* buttons[] = {&splashBtn, &burningBtn, &freezingBtn};
    for (int i = 0; i < 3; ++i) {
        const float bx = left + static_cast<float>(i) * (thirdW + 8.f);
        *buttons[i] = makeRect(bx, y, thirdW, 30.f);
        const bool owned = tower.hasEffect(tags[i]);
        const int price = effectPrice(tags[i]);
        const bool affordable = gold >= price;
        drawButton(window, *buttons[i], tags[i],
                   owned ? sf::Color(55, 62, 72)
                         : (affordable ? colors[i] : sf::Color(70, 60, 60)),
                   false, 1.6f);
        const std::string under = owned ? "OWNED" : ("$" + std::to_string(price));
        drawLabel(window, under,
                  bx + (thirdW - static_cast<float>(under.size()) * 8.4f) * 0.5f, y + 34.f, 1.4f,
                  owned ? sf::Color(120, 200, 120)
                        : (affordable ? sf::Color(255, 210, 70) : sf::Color(200, 80, 80)));
    }
    y += 54.f;

    const float halfW = (fullW - 8.f) * 0.5f;
    const bool canUp = tower.canUpgrade();
    upgradeBtn = makeRect(left, y, halfW, 32.f);
    drawButton(window, upgradeBtn,
               canUp ? ("UPGRADE $" + std::to_string(tower.getUpgradeCost())) : "MAX LEVEL",
               canUp ? sf::Color(50, 120, 80) : sf::Color(60, 65, 75), false, 1.6f);
    sellBtn = makeRect(left + halfW + 8.f, y, halfW, 32.f);
    drawButton(window, sellBtn, "SELL +$" + std::to_string(tower.getRefundValue()),
               sf::Color(140, 55, 55), false, 1.6f);
}

std::string Hud::handlePlayClick(sf::Vector2f pos, const Tower* selected) {
    if (contains(shopListArea, pos)) {
        for (const auto& row : shopRows) {
            if (!contains(row.second, pos)) {
                continue;
            }
            // Only towers the player can afford can be bought.
            if (row.first != shopSelection && gold < priceOf(row.first)) {
                return "none";
            }
            shopSelection = (shopSelection == row.first) ? ShopSelection::None : row.first;
            std::string name = shopItem(row.first).name;
            std::transform(name.begin(), name.end(), name.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return "buy_" + name;
        }
        return "none";
    }
    if (selected != nullptr && contains(upgradeBtn, pos)) {
        return "upgrade";
    }
    if (selected != nullptr && contains(sellBtn, pos)) {
        return "sell";
    }
    if (selected != nullptr && contains(targetingBtn, pos)) {
        return "cycle_strategy";
    }
    if (selected != nullptr && contains(splashBtn, pos)) {
        return "add_splash";
    }
    if (selected != nullptr && contains(burningBtn, pos)) {
        return "add_burning";
    }
    if (selected != nullptr && contains(freezingBtn, pos)) {
        return "add_freezing";
    }
    if (contains(startWaveBtn, pos)) {
        return "start_wave";
    }
    if (contains(newMapBtn, pos)) {
        return "new_map";
    }
    if (contains(playFullscreenBtn, pos)) {
        return "toggle_fullscreen";
    }
    if (contains(playOverlapBtn, pos)) {
        critterOverlap = !critterOverlap;
        return "toggle_overlap";
    }
    return "none";
}

void Hud::drawGameOver(sf::RenderWindow& window, int wave) const {
    const float w = static_cast<float>(window.getSize().x);
    const float h = static_cast<float>(window.getSize().y);

    sf::RectangleShape bg(sf::Vector2f(w, h));
    bg.setFillColor(sf::Color(18, 24, 32));
    window.draw(bg);

    sf::RectangleShape panel(sf::Vector2f(480.f, 360.f));
    panel.setPosition((w - 480.f) * 0.5f, (h - 360.f) * 0.5f);
    panel.setFillColor(sf::Color(28, 38, 52));
    panel.setOutlineThickness(2.f);
    panel.setOutlineColor(sf::Color(70, 110, 150));
    window.draw(panel);

    const float px = panel.getPosition().x;
    const float py = panel.getPosition().y;
    const auto centerX = [&](const std::string& text, float scale) {
        const float textW = static_cast<float>(text.size()) * 6.f * scale;
        return px + (480.f - textW) * 0.5f;
    };

    drawLabel(window, "GAME OVER", centerX("GAME OVER", 3.f), py + 36.f, 3.f,
              sf::Color(235, 80, 70));
    drawLabel(window, "NO HEARTS LEFT", centerX("NO HEARTS LEFT", 2.f), py + 90.f, 2.f,
              sf::Color(220, 225, 235));
    const std::string waveLine = "WAVE " + std::to_string(wave);
    drawLabel(window, waveLine, centerX(waveLine, 2.5f), py + 130.f, 2.5f,
              sf::Color(230, 120, 230));

    gameOverAgainBtn = makeRect(px + 90.f, py + 190.f, 300.f, 52.f);
    drawButton(window, gameOverAgainBtn, "PLAY AGAIN", sf::Color(40, 130, 90));

    gameOverMenuBtn = makeRect(px + 90.f, py + 260.f, 300.f, 52.f);
    drawButton(window, gameOverMenuBtn, "MAIN MENU", sf::Color(50, 70, 95));
}

std::string Hud::handleGameOverClick(sf::Vector2f pos) const {
    if (contains(gameOverAgainBtn, pos)) {
        return "again";
    }
    if (contains(gameOverMenuBtn, pos)) {
        return "menu";
    }
    return "none";
}

bool Hud::clickedDemos(sf::Vector2f pos) const {
    return contains(demosBtn, pos);
}

void Hud::drawMapDemo(sf::RenderWindow& window, const std::string& name,
                      const std::string& rule, bool valid, int index, int count) const {
    const float w = static_cast<float>(window.getSize().x);
    const float h = static_cast<float>(window.getSize().y);
    const float x = w - kSidebarWidth;

    // Same sidebar background as during play.
    sf::RectangleShape side(sf::Vector2f(kSidebarWidth, h));
    side.setPosition(x, 0.f);
    side.setFillColor(sf::Color(22, 28, 38));
    window.draw(side);

    sf::RectangleShape div(sf::Vector2f(2.f, h));
    div.setPosition(x, 0.f);
    div.setFillColor(sf::Color(55, 75, 100));
    window.draw(div);

    float y = 18.f;
    drawLabel(window, "MAP RULES DEMO", x + 18.f, y, 2.f, sf::Color(160, 175, 195));
    y += 26.f;
    drawLabel(window, "EXAMPLE " + std::to_string(index + 1) + "/" + std::to_string(count),
              x + 18.f, y, 1.6f, sf::Color(120, 140, 160));
    y += 34.f;

    drawLabel(window, name, x + 18.f, y, 2.5f, sf::Color::White);
    y += 40.f;

    // The result comes straight from Map::isValid().
    drawLabel(window, "MAP::ISVALID():", x + 18.f, y, 1.6f, sf::Color(160, 175, 195));
    y += 20.f;
    drawLabel(window, valid ? "VALID" : "INVALID", x + 18.f, y, 3.f,
              valid ? sf::Color(80, 210, 110) : sf::Color(235, 80, 70));
    y += 44.f;

    // The rule, one line per '\n'.
    drawLabel(window, "RULE:", x + 18.f, y, 1.6f, sf::Color(160, 175, 195));
    y += 20.f;
    std::size_t start = 0;
    while (start <= rule.size()) {
        const std::size_t end = rule.find('\n', start);
        const std::string line = rule.substr(start, end == std::string::npos ? std::string::npos
                                                                              : end - start);
        drawLabel(window, line, x + 18.f, y, 1.6f, sf::Color(220, 225, 235));
        y += 18.f;
        if (end == std::string::npos) {
            break;
        }
        start = end + 1;
    }
    y += 24.f;

    const float half = (kSidebarWidth - 28.f - 8.f) * 0.5f;
    demoPrevBtn = makeRect(x + 14.f, y, half, 40.f);
    drawButton(window, demoPrevBtn, "PREV", sf::Color(50, 70, 95));
    demoNextBtn = makeRect(x + 14.f + half + 8.f, y, half, 40.f);
    drawButton(window, demoNextBtn, "NEXT", sf::Color(50, 70, 95));
    y += 48.f;
    demoBackBtn = makeRect(x + 14.f, y, kSidebarWidth - 28.f, 40.f);
    drawButton(window, demoBackBtn, "BACK TO MENU", sf::Color(120, 50, 140));
    y += 54.f;
    drawLabel(window, "OR ARROW KEYS / ESC", x + 18.f, y, 1.6f, sf::Color(120, 140, 160));
}

std::string Hud::handleMapDemoClick(sf::Vector2f pos) const {
    if (contains(demoPrevBtn, pos)) {
        return "prev";
    }
    if (contains(demoNextBtn, pos)) {
        return "next";
    }
    if (contains(demoBackBtn, pos)) {
        return "back";
    }
    return "none";
}

void Hud::drawDemos(sf::RenderWindow& window) const {
    const float w = static_cast<float>(window.getSize().x);
    const float h = static_cast<float>(window.getSize().y);

    sf::RectangleShape bg(sf::Vector2f(w, h));
    bg.setFillColor(sf::Color(18, 24, 32));
    window.draw(bg);

    // Same panel style as the start menu.
    sf::RectangleShape panel(sf::Vector2f(480.f, 560.f));
    panel.setPosition((w - 480.f) * 0.5f, (h - 560.f) * 0.5f);
    panel.setFillColor(sf::Color(28, 38, 52));
    panel.setOutlineThickness(2.f);
    panel.setOutlineColor(sf::Color(70, 110, 150));
    window.draw(panel);

    const float px = panel.getPosition().x;
    const float py = panel.getPosition().y;
    drawLabel(window, "DEMOS", px + 195.f, py + 28.f, 3.f, sf::Color(220, 235, 255));

    // Assignments 1 and 2: map rules and the Observer pattern.
    drawLabel(window, "MAP AND OBSERVER", px + 40.f, py + 80.f, 2.f, sf::Color(160, 175, 195));
    demoMapRulesBtn = makeRect(px + 90.f, py + 104.f, 300.f, 40.f);
    drawButton(window, demoMapRulesBtn, "MAP RULES", sf::Color(50, 70, 95));
    demoMapObserverBtn = makeRect(px + 90.f, py + 150.f, 300.f, 40.f);
    drawButton(window, demoMapObserverBtn, "MAP OBSERVER", sf::Color(50, 70, 95));
    demoCritterObserverBtn = makeRect(px + 90.f, py + 196.f, 300.f, 40.f);
    drawButton(window, demoCritterObserverBtn, "CRITTER OBSERVER", sf::Color(50, 70, 95));

    // Assignment 3: Strategy, Factory and Decorator patterns.
    drawLabel(window, "DESIGN PATTERNS", px + 40.f, py + 262.f, 2.f, sf::Color(160, 175, 195));
    demoStrategyBtn = makeRect(px + 90.f, py + 286.f, 300.f, 40.f);
    drawButton(window, demoStrategyBtn, "TOWER STRATEGY", sf::Color(40, 100, 120));
    demoFactoryBtn = makeRect(px + 90.f, py + 332.f, 300.f, 40.f);
    drawButton(window, demoFactoryBtn, "CRITTER FACTORY", sf::Color(40, 100, 120));
    demoDecoratorBtn = makeRect(px + 90.f, py + 378.f, 300.f, 40.f);
    drawButton(window, demoDecoratorBtn, "TOWER DECORATOR", sf::Color(40, 100, 120));

    demosBackBtn = makeRect(px + 90.f, py + 450.f, 300.f, 44.f);
    drawButton(window, demosBackBtn, "BACK TO MENU", sf::Color(120, 50, 140));
    drawLabel(window, "OR PRESS ESC", px + 168.f, py + 510.f, 1.6f, sf::Color(120, 140, 160));
}

std::string Hud::handleDemosClick(sf::Vector2f pos) const {
    if (contains(demoMapRulesBtn, pos)) return "map_rules";
    if (contains(demoMapObserverBtn, pos)) return "map_observer";
    if (contains(demoCritterObserverBtn, pos)) return "critter_observer";
    if (contains(demoStrategyBtn, pos)) return "tower_strategy";
    if (contains(demoFactoryBtn, pos)) return "critter_factory";
    if (contains(demoDecoratorBtn, pos)) return "tower_decorator";
    if (contains(demosBackBtn, pos)) return "back";
    return "none";
}

void Hud::setTargetingName(const std::string& name) { targetingName = name; }

bool Hud::clickedMapEditor(sf::Vector2f pos) const {
    return contains(mapEditorBtn, pos);
}

void Hud::drawMapEditor(sf::RenderWindow& window, EditorTool tool, bool valid,
                        const std::string& problem, int unused,
                        const std::string& message) const {
    const float w = static_cast<float>(window.getSize().x);
    const float h = static_cast<float>(window.getSize().y);
    const float x = w - kSidebarWidth;

    // Same sidebar background as during play.
    sf::RectangleShape side(sf::Vector2f(kSidebarWidth, h));
    side.setPosition(x, 0.f);
    side.setFillColor(sf::Color(22, 28, 38));
    window.draw(side);

    sf::RectangleShape div(sf::Vector2f(2.f, h));
    div.setPosition(x, 0.f);
    div.setFillColor(sf::Color(55, 75, 100));
    window.draw(div);

    float y = 18.f;
    drawLabel(window, "MAP EDITOR", x + 18.f, y, 2.5f, sf::Color::White);
    y += 30.f;
    drawLabel(window, "CLICK OR DRAG ON THE MAP", x + 18.f, y, 1.6f, sf::Color(120, 140, 160));
    y += 18.f;
    drawLabel(window, "RIGHT CLICK ERASES", x + 18.f, y, 1.6f, sf::Color(120, 140, 160));
    y += 30.f;

    // Tools, two per row. The selected one has a yellow outline.
    drawLabel(window, "TOOL", x + 18.f, y, 2.f, sf::Color(160, 175, 195));
    y += 22.f;
    const float half = (kSidebarWidth - 28.f - 8.f) * 0.5f;
    editorPathBtn = makeRect(x + 14.f, y, half, 40.f);
    drawButton(window, editorPathBtn, "PATH", sf::Color(150, 125, 80), tool == EditorTool::Path);
    editorEraseBtn = makeRect(x + 14.f + half + 8.f, y, half, 40.f);
    drawButton(window, editorEraseBtn, "ERASE", sf::Color(55, 110, 60), tool == EditorTool::Scenery);
    y += 48.f;
    editorEntryBtn = makeRect(x + 14.f, y, half, 40.f);
    drawButton(window, editorEntryBtn, "ENTRY", sf::Color(50, 90, 170), tool == EditorTool::Entry);
    editorExitBtn = makeRect(x + 14.f + half + 8.f, y, half, 40.f);
    drawButton(window, editorExitBtn, "EXIT", sf::Color(170, 55, 55), tool == EditorTool::Exit);
    y += 60.f;

    // Whether the map can be played, straight from Map::isValid().
    drawLabel(window, valid ? "VALID" : "INVALID", x + 18.f, y, 3.f,
              valid ? sf::Color(80, 210, 110) : sf::Color(235, 80, 70));
    y += 32.f;
    std::string notes = problem;
    if (valid && unused > 0) {
        notes = std::to_string(unused) + " PATH CELL" + (unused == 1 ? "" : "S") +
                " NOT ON\nTHE ROUTE: CRITTERS\nNEVER WALK THERE";
    }
    std::size_t start = 0;
    while (!notes.empty() && start <= notes.size()) {
        const std::size_t end = notes.find('\n', start);
        drawLabel(window, notes.substr(start, end == std::string::npos ? std::string::npos : end - start),
                  x + 18.f, y, 1.6f, sf::Color(220, 225, 235));
        y += 18.f;
        if (end == std::string::npos) {
            break;
        }
        start = end + 1;
    }
    y = std::max(y + 16.f, 300.f);

    editorPlayBtn = makeRect(x + 14.f, y, kSidebarWidth - 28.f, 44.f);
    drawButton(window, editorPlayBtn, "PLAY THIS MAP",
               valid ? sf::Color(40, 130, 90) : sf::Color(60, 65, 75));
    y += 52.f;
    editorSaveBtn = makeRect(x + 14.f, y, half, 40.f);
    drawButton(window, editorSaveBtn, "SAVE", valid ? sf::Color(50, 70, 95) : sf::Color(60, 65, 75));
    editorClearBtn = makeRect(x + 14.f + half + 8.f, y, half, 40.f);
    drawButton(window, editorClearBtn, "CLEAR", sf::Color(140, 55, 55));
    y += 48.f;
    editorBackBtn = makeRect(x + 14.f, y, kSidebarWidth - 28.f, 40.f);
    drawButton(window, editorBackBtn, "BACK TO MENU", sf::Color(120, 50, 140));
    y += 54.f;

    if (!message.empty()) {
        drawLabel(window, message, x + 18.f, y, 1.6f, sf::Color(255, 220, 100));
    }
}

std::string Hud::handleMapEditorClick(sf::Vector2f pos) const {
    if (contains(editorPathBtn, pos)) return "tool_path";
    if (contains(editorEntryBtn, pos)) return "tool_entry";
    if (contains(editorExitBtn, pos)) return "tool_exit";
    if (contains(editorEraseBtn, pos)) return "tool_erase";
    if (contains(editorClearBtn, pos)) return "clear";
    if (contains(editorSaveBtn, pos)) return "save";
    if (contains(editorPlayBtn, pos)) return "play";
    if (contains(editorBackBtn, pos)) return "back";
    return "none";
}
