/**
 * @file CritterView.cpp
 * @brief Implements CritterView: a distinct silhouette per critter kind and a health bar.
 *
 * Screen x comes from the critter's column and y from its row (both floats, so
 * critters move smoothly between cells).
 */
#include "CritterView.h"
#include <algorithm>
#include <cmath>
#include <string>

#include "SimpleText.h"

namespace {

/** @return value with one decimal, e.g. "1.2". */
std::string oneDecimal(float value) {
    const int tenths = static_cast<int>(std::lround(value * 10.f));
    return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10);
}

sf::Vector2f cellCenter(const Critter& c, float cellSize, float ox, float oy) {
	return { ox + c.getCol() * cellSize + cellSize * 0.5f,
            oy + c.getRow() * cellSize + cellSize * 0.5f };
}

}

sf::Color CritterView::getColorForKind(CritterKind kind) const {
	switch (kind) {
		case CritterKind::Normal:	return sf::Color(220, 80, 80);	//Red
		case CritterKind::Armored:	return sf::Color(70, 130, 220);	//Blue
        case CritterKind::Fast:		return sf::Color(245, 195, 65);	//Yellow
        case CritterKind::Boss:		return sf::Color(160, 70, 200);	//Purple
		default:					return sf::Color::White;
	}
}

int CritterView::pickCritterId(const std::vector<Critter>& critters, sf::Vector2f mouse,float cellSize,
    float originX,float originY){
    // Click radius: a little bigger than the drawn critter, so it is easy to hit.
    float bestDistance = cellSize * 0.4f;
    int bestId = -1;
    for (const Critter& critter : critters) {
        if (!critter.isAlive()) {
            continue;
        }
        const sf::Vector2f c = cellCenter(critter, cellSize, originX, originY);
        const float distance = std::hypot(mouse.x - c.x, mouse.y - c.y); // finding how far the mouse is to this critterView
        if (distance <= bestDistance) { // if the click is within a certain range of the cellsize
            bestDistance = distance;
            bestId = critter.getId();
        }
    }
    return bestId;
}


void CritterView::draw(sf::RenderWindow& window,
						const std::vector<Critter>& critters,
						float cellSize,
						float originX,
						float originY, int selectedId) const {
    for (const auto& critter : critters) {
		drawOne(window, critter, cellSize, originX, originY, critter.getId()==selectedId);
	}
}

const Critter* CritterView::findById(const std::vector<Critter>& critters, int id) {
    for (const Critter& critter : critters) {
        if (critter.getId() == id && critter.isAlive()) {
            return &critter;
        }
    }
    return nullptr;
}


void CritterView::drawOne(sf::RenderWindow& window, const Critter& critter,
							float cellSize, float originX, float originY, bool selected) const {
	if (!critter.isAlive()) {
		return;
	}

	const sf::Vector2f c = cellCenter(critter, cellSize, originX, originY);
	const float s = cellSize;

    // Selection ring (the critter being inspected), drawn behind the critter.
    if (selected) {
        sf::CircleShape ring(s * 0.38f);
        ring.setOrigin(ring.getRadius(), ring.getRadius());
        ring.setPosition(c);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(2.f);
        ring.setOutlineColor(sf::Color::White);
        window.draw(ring);
    }

	// 1. Render Critter Base Silhouette by Kind
	const CritterKind kind = critter.getKind();

    if (kind == CritterKind::Normal) {
        // Round Body
        sf::CircleShape body(s * 0.26f);
        body.setOrigin(body.getRadius(), body.getRadius());
        body.setPosition(c);
        body.setFillColor(getColorForKind(kind));
        body.setOutlineThickness(1.5f);
        body.setOutlineColor(sf::Color(140, 30, 30));
        window.draw(body);

        // Inner Core Dot
        sf::CircleShape core(s * 0.09f);
        core.setOrigin(core.getRadius(), core.getRadius());
        core.setPosition(c);
        core.setFillColor(sf::Color(255, 180, 180));
        window.draw(core);

    }
    else if (kind == CritterKind::Boss) {
        // Large purple hexagon with a crown of spikes: bigger than every other kind.
        sf::CircleShape body(s * 0.36f, 6);
        body.setOrigin(body.getRadius(), body.getRadius());
        body.setPosition(c);
        body.setRotation(30.f);
        body.setFillColor(getColorForKind(kind));
        body.setOutlineThickness(2.f);
        body.setOutlineColor(sf::Color(235, 200, 255));
        window.draw(body);

        for (int i = 0; i < 3; ++i) {
            sf::ConvexShape spike;
            spike.setPointCount(3);
            const float x = c.x + (static_cast<float>(i) - 1.f) * s * 0.14f;
            spike.setPoint(0, {x - s * 0.06f, c.y - s * 0.10f});
            spike.setPoint(1, {x, c.y - s * 0.24f});
            spike.setPoint(2, {x + s * 0.06f, c.y - s * 0.10f});
            spike.setFillColor(sf::Color(255, 215, 80));
            window.draw(spike);
        }

        sf::CircleShape eye(s * 0.08f);
        eye.setOrigin(eye.getRadius(), eye.getRadius());
        eye.setPosition(c.x, c.y + s * 0.06f);
        eye.setFillColor(sf::Color(255, 240, 255));
        window.draw(eye);
    }
    else if (kind == CritterKind::Armored) {
        // Heavy Octagon / Square Shield Base
        sf::RectangleShape shield(sf::Vector2f(s * 0.46f, s * 0.46f));
        shield.setOrigin(shield.getSize().x * 0.5f, shield.getSize().y * 0.5f);
        shield.setPosition(c);
        shield.setFillColor(getColorForKind(kind));
        shield.setOutlineThickness(2.f);
        shield.setOutlineColor(sf::Color(200, 220, 255));
        window.draw(shield);

        // Inner Armor Plate
        sf::RectangleShape plate(sf::Vector2f(s * 0.24f, s * 0.24f));
        plate.setOrigin(plate.getSize().x * 0.5f, plate.getSize().y * 0.5f);
        plate.setPosition(c);
        plate.setFillColor(sf::Color(30, 50, 90));
        window.draw(plate);

    }
    else { // Fast
        // Forward-facing Triangle / Diamond Silhouette
        sf::ConvexShape diamond;
        diamond.setPointCount(4);
        diamond.setPoint(0, { 0.f, -s * 0.28f });
        diamond.setPoint(1, { s * 0.20f, 0.f });
        diamond.setPoint(2, { 0.f, s * 0.28f });
        diamond.setPoint(3, { -s * 0.20f, 0.f });
        diamond.setPosition(c);
        diamond.setFillColor(getColorForKind(kind));
        diamond.setOutlineThickness(1.5f);
        diamond.setOutlineColor(sf::Color(255, 240, 150));
        window.draw(diamond);

        // Speed Streak Core
        sf::ConvexShape streak;
        streak.setPointCount(4);
        streak.setPoint(0, { 0.f, -s * 0.14f });
        streak.setPoint(1, { s * 0.08f, 0.f });
        streak.setPoint(2, { 0.f, s * 0.14f });
        streak.setPoint(3, { -s * 0.08f, 0.f });
        streak.setPosition(c);
        streak.setFillColor(sf::Color(255, 255, 220));
        window.draw(streak);
    }

    // 2. Health Bar Background
    const bool boss = (kind == CritterKind::Boss);  // bigger body: wider bar, higher up
    const float barW = s * (boss ? 0.85f : 0.65f);
    const float barH = s * 0.08f;
    const float barX = c.x - barW * 0.5f;
    const float barY = c.y - s * (boss ? 0.48f : 0.36f);

    sf::RectangleShape hpBg(sf::Vector2f(barW, barH));
    hpBg.setPosition(barX, barY);
    hpBg.setFillColor(sf::Color(40, 15, 15));
    hpBg.setOutlineThickness(1.f);
    hpBg.setOutlineColor(sf::Color(15, 15, 20));
    window.draw(hpBg);

    // 3. Health Bar Fill
    float ratio = static_cast<float>(critter.getHitPoints()) /
        static_cast<float>(critter.getMaxHitPoints());
    ratio = std::clamp(ratio, 0.f, 1.f);

    sf::RectangleShape hpFill(sf::Vector2f(barW * ratio, barH));
    hpFill.setPosition(barX, barY);
    hpFill.setFillColor((ratio > 0.4f) ? sf::Color(60, 220, 80) : sf::Color(230, 60, 50));
    window.draw(hpFill);
}

void CritterView::drawCharacteristics(sf::RenderWindow& window, const Critter& critter,
    float originX, float originY, float width, float height) {
    // Panel background, in the same colours as the sidebar.
    sf::RectangleShape box(sf::Vector2f(width, height));
    box.setPosition(originX, originY);
    box.setFillColor(sf::Color(32, 40, 54));
    box.setOutlineThickness(2.f);
    box.setOutlineColor(sf::Color(55, 75, 100));
    window.draw(box);

    // Only A-Z, 0-9, space and $ / + - . : ( ) % < > exist in SimpleText's font,
    // and it has no line breaks: so one string per line, each drawn at its own y.
    const char* kindName = "NORMAL";
    if (critter.getKind() == CritterKind::Armored) {
        kindName = "ARMORED";
    }
    else if (critter.getKind() == CritterKind::Fast) {
        kindName = "FAST";
    }
    else if (critter.getKind() == CritterKind::Boss) {
        kindName = "BOSS";
    }
    const std::vector<std::string> lines = {
        std::string("CRITTER: ") + kindName,
        "LEVEL: " + std::to_string(critter.getLevel()),
        "HP: " + std::to_string(critter.getHitPoints()) + "/" + std::to_string(critter.getMaxHitPoints()),
        "SPEED: " + oneDecimal(critter.getSpeed()) +
            (critter.getSpeed() < critter.getBaseSpeed() ? " (SLOWED)" : ""),
        "STRENGTH: " + std::to_string(critter.getStrength()),
        "REWARD: $" + std::to_string(critter.getReward()),
        "STEALS $" + std::to_string(critter.getCoinsStolen()) + " AT EXIT",
    };

    const float scale = 2.f;
    const float lineStep = 7.f * scale + 6.f; // glyph height + gap
    const float padding = 12.f;
    float y = originY + padding;
    for (const std::string& line : lines) {
        SimpleText::draw(window, line, originX + padding, y, scale, sf::Color::White);
        y += lineStep;
    }
}

