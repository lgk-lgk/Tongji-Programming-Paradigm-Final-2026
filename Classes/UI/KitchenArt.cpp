#include "KitchenArt.h"

#include <algorithm>
#include <initializer_list>

namespace kitchen::art {

using namespace cocos2d;

Color4F rgb(unsigned value, float opacity) {
    return {static_cast<float>((value >> 16) & 255) / 255.f,
            static_cast<float>((value >> 8) & 255) / 255.f,
            static_cast<float>(value & 255) / 255.f, opacity};
}

void rectangle(DrawNode* draw, const Rect& area, const Color4F& color) {
    draw->drawSolidRect(area.origin, {area.getMaxX(), area.getMaxY()}, color);
}

void rule(DrawNode* draw, Vec2 from, Vec2 to, float width, const Color4F& color) {
    draw->drawSegment(from, to, width / 2, color);
}

void outline(DrawNode* draw, const Rect& area, const Color4F& color) {
    draw->drawRect(area.origin, {area.getMaxX(), area.getMaxY()}, color);
}

namespace {

void rect(DrawNode* draw, float x, float y, float width, float height, unsigned color, float alpha = 1.f) {
    rectangle(draw, {x, y, width, height}, rgb(color, alpha));
}

void oval(DrawNode* draw, Vec2 at, float width, float height, unsigned color, float alpha = 1.f) {
    draw->drawSolidCircle(at, 1, 0, 22, width / 2, height / 2, rgb(color, alpha));
}

void shape(DrawNode* draw, std::initializer_list<Vec2> points, unsigned color, float alpha = 1.f) {
    draw->drawSolidPoly(points.begin(), static_cast<unsigned>(points.size()), rgb(color, alpha));
}

// Small deterministic markings remain stable between frames and builds.
unsigned grain(unsigned x, unsigned y) {
    unsigned value = x * 104729u + y * 8191u;
    value ^= value >> 7;
    return value * 262147u;
}

void plant(DrawNode* draw, Vec2 at, float scale) {
    const auto p = [at, scale](float x, float y) { return at + Vec2(x, y) * scale; };
    oval(draw, p(1, -9), 41 * scale, 9 * scale, 0x111b18, .7f);
    shape(draw, {p(-13, 10), p(14, 10), p(10, -8), p(-8, -8)}, 0x88543a);
    rect(draw, at.x - 15 * scale, at.y + 6 * scale, 30 * scale, 5 * scale, 0xac704a);
    rule(draw, p(1, 7), p(3, 42), scale, rgb(0x35563a));
    shape(draw, {p(2, 29), p(-9, 48), p(-20, 52), p(-17, 37), p(-7, 29)}, 0x547353);
    shape(draw, {p(2, 22), p(16, 38), p(24, 34), p(18, 22), p(7, 17)}, 0x6e8051);
    shape(draw, {p(3, 17), p(-9, 30), p(-23, 27), p(-16, 16), p(-6, 13)}, 0x425d43);
    shape(draw, {p(3, 32), p(10, 52), p(18, 56), p(19, 46), p(13, 34)}, 0x879367);
    rule(draw, p(-17, 43), p(-1, 30), scale * .65f, rgb(0x9b9b6a, .6f));
}

void plate(DrawNode* draw, Vec2 at, float scale) {
    oval(draw, at + Vec2(0, -1.5f * scale), 28 * scale, 20 * scale, 0x252e2a, .7f);
    oval(draw, at, 27 * scale, 20 * scale, 0xe4d8bd);
    oval(draw, at, 21 * scale, 15 * scale, 0xa4a595);
    oval(draw, at + Vec2(0, .3f * scale), 18 * scale, 12 * scale, 0xf5e9cf);
}

} // namespace

void backdrop(Node* parent) {
    auto* base = LayerGradient::create(Color4B(rgb(0x21342c)), Color4B(rgb(0x121c19)), {-0.25f, -1.f});
    base->setContentSize({1280, 720});
    parent->addChild(base);
}

void receipt(DrawNode* draw, const Rect& area, bool darkBackdrop) {
    const auto x = area.getMinX();
    const auto y = area.getMinY();
    const auto width = area.size.width;
    const auto height = area.size.height;
    rect(draw, x + 2, y - 5, width, height, 0x0c1512, .70f);
    rect(draw, x, y, width, height, 0xf3e6cb);
    rect(draw, x + 1, y + height - 3, width - 2, 2, 0xfff2d4);
    rect(draw, x, y, width, 5, 0xe5d1ac);
    for (float cut = x + 6; cut < x + width - 4; cut += 9) {
        shape(draw, {{cut - 3, y}, {cut, y + 2.8f}, {cut + 3, y}}, darkBackdrop ? 0x1a2822 : 0x2d3a33);
    }
}

void storefront(DrawNode* draw) {
    const Rect print(567, 65, 651, 574);
    rect(draw, 572, 58, 650, 574, 0x0b1512, .75f);
    rectangle(draw, print, rgb(0x2c443e));
    for (int y = 0; y < 19; ++y) {
        rect(draw, 568, 66.f + 30.f * y, 649, 30, 0x171f1e, .10f + .027f * y);
    }
    oval(draw, {1165, 590}, 77, 77, 0xf4cb89, .07f);
    oval(draw, {1165, 590}, 47, 47, 0xf4cb89, .10f);
    oval(draw, {1165, 590}, 23, 23, 0xf4cb89, .86f);
    // Neighboring rooftops and windows sit behind the lit facade.
    shape(draw, {{568, 429}, {611, 444}, {611, 464}, {643, 464}, {664, 447}, {664, 204}, {568, 204}}, 0x23352e);
    shape(draw, {{1082, 452}, {1122, 456}, {1147, 489}, {1194, 489}, {1217, 470}, {1217, 201}, {1082, 201}}, 0x24362f);
    for (float x : {586.f, 611.f, 1161.f, 1185.f}) {
        rect(draw, x, 379, 13, 23, 0x131e1a);
        rect(draw, x + 3, 383, 7, 15, 0xc19b59, .5f);
    }
    rect(draw, 568, 66, 649, 153, 0x344138);
    rect(draw, 568, 160, 649, 13, 0x495044);
    rect(draw, 568, 143, 649, 12, 0x202f29);
    shape(draw, {{650, 179}, {1076, 185}, {1167, 124}, {992, 97}, {616, 125}}, 0xd7954e, .12f);
    shape(draw, {{683, 186}, {1022, 184}, {1109, 128}, {741, 130}}, 0xf0af5f, .09f);
    for (int i = 0; i < 31; ++i) {
        const float x = 582.f + static_cast<float>(grain(i, 9) % 610);
        const float y = 83.f + static_cast<float>(grain(i, 7) % 56);
        rect(draw, x, y, 7.f + static_cast<float>(i % 5), 1, i % 3 ? 0x677361 : 0xd99a60, .45f);
    }
    rect(draw, 635, 194, 514, 345, 0x15231d);
    rect(draw, 646, 201, 480, 338, 0x674737);
    rect(draw, 647, 278, 478, 230, 0x8d6548);
    for (int row = 0; row < 16; ++row) {
        const float y = 207.f + row * 20.f;
        rect(draw, 647, y, 478, 1, 0x352b23, .57f);
        for (int col = 0; col < 10; ++col) {
            const float x = 650.f + col * 46.f + ((row % 2) * 18.f);
            rect(draw, x, y, 1, 20, 0x392d25, .55f);
            rect(draw, x + 3, y + 16, 27, 1, 0xbb9467, .24f);
        }
    }
    rect(draw, 631, 530, 513, 9, 0x101d18);
    rect(draw, 635, 538, 506, 7, 0x938268);
    rect(draw, 654, 546, 472, 48, 0x21342a);
    rect(draw, 654, 594, 472, 3, 0x77917a);
    outline(draw, {701, 551, 377, 34}, rgb(0x967a4d));
    rect(draw, 715, 568, 31, 1, 0xc79f62);
    rect(draw, 1034, 568, 30, 1, 0xc79f62);

    // Side jamb, deep sill, two panes, and warm kitchen behind the glass.
    rect(draw, 669, 276, 262, 172, 0x303029);
    rect(draw, 678, 287, 243, 154, 0x805632);
    rect(draw, 682, 293, 235, 142, 0xbc8050);
    rect(draw, 682, 335, 235, 100, 0xcf965e);
    rect(draw, 682, 379, 235, 56, 0xdcab73);
    for (int mark = 0; mark < 10; ++mark) {
        const float x = 686.f + mark * 23.f;
        rect(draw, x, 294, 1, 87, 0x875c39, .40f);
    }
    rect(draw, 681, 323, 236, 12, 0x4d4f35);
    rect(draw, 682, 333, 235, 3, 0xf0bd7e);
    for (float x : {717.f, 823.f, 884.f}) {
        rect(draw, x, 405, 2, 28, 0x5e4831);
        shape(draw, {{x - 13, 400}, {x - 7, 410}, {x + 8, 410}, {x + 14, 400}}, 0x5f523a);
        oval(draw, {x, 399}, 26, 5, 0xffdd9b);
    }
    oval(draw, {749, 343}, 49, 12, 0xe7ca99);
    oval(draw, {749, 348}, 26, 10, 0x6a8351);
    rect(draw, 831, 337, 42, 10, 0x4f5137);
    rect(draw, 827, 347, 50, 3, 0xede0b6);
    oval(draw, {881, 348}, 12, 21, 0x80543c);
    rule(draw, {873, 362}, {871, 376}, 2, rgb(0x605039));
    rule(draw, {883, 361}, {888, 377}, 2, rgb(0x605039));
    shape(draw, {{699, 295}, {722, 295}, {783, 438}, {772, 438}}, 0xffefb5, .13f);
    shape(draw, {{805, 295}, {814, 295}, {885, 438}, {876, 438}}, 0xffefb5, .13f);
    rect(draw, 799, 291, 8, 147, 0x394338);
    rect(draw, 800, 292, 2, 145, 0x7b7956);
    rect(draw, 669, 276, 262, 9, 0xc29666);
    rect(draw, 666, 269, 268, 6, 0x354838);

    rect(draw, 952, 207, 140, 239, 0x302d21);
    rect(draw, 961, 214, 119, 223, 0x526048);
    rect(draw, 967, 220, 106, 211, 0x324639);
    rect(draw, 975, 301, 89, 121, 0xdfa669);
    rect(draw, 977, 309, 85, 104, 0xc18957);
    shape(draw, {{983, 309}, {1001, 309}, {1051, 416}, {1040, 416}}, 0xffe0a2, .28f);
    rect(draw, 1017, 303, 4, 115, 0x52604a);
    rect(draw, 975, 333, 88, 3, 0x635c43);
    rect(draw, 975, 237, 89, 48, 0x3d5646);
    outline(draw, {980, 241, 79, 38}, rgb(0x687458));
    oval(draw, {1057, 290}, 7, 7, 0xe1b26b);
    rect(draw, 947, 201, 147, 9, 0xa28a67);
    rect(draw, 941, 193, 160, 6, 0x616452);

    // Canvas awning, small seams and alternating brush-toned stripes.
    shape(draw, {{650, 539}, {1123, 539}, {1149, 455}, {628, 455}}, 0x342e24, .9f);
    for (int i = 0; i < 12; ++i) {
        const float left = static_cast<float>(i);
        const float next = left + 1;
        const unsigned fill = i % 2 == 0 ? 0xa46447 : 0xc9ae7b;
        const unsigned hem = i % 2 == 0 ? 0x8f5038 : 0xb79765;
        shape(draw, {{649 + left * 39.5f, 535}, {649 + next * 39.5f, 535},
                     {627 + next * 43.4f, 470}, {627 + left * 43.4f, 470}}, fill);
        shape(draw, {{627 + left * 43.4f, 470}, {627 + next * 43.4f, 470},
                     {625 + next * 43.6f, 459}, {630 + left * 43.4f, 458}}, hem);
        rule(draw, {651 + left * 39.5f, 533}, {630 + left * 43.4f, 471}, 1, rgb(0xf4d8a3, .3f));
    }
    rect(draw, 649, 531, 474, 4, 0xe2bb81, .54f);
    rect(draw, 652, 218, 273, 10, 0x303c32);
    for (int i = 0; i < 13; ++i) {
        rect(draw, 650.f + i * 20.f, 227, 1, 32, 0x334337, .58f);
    }
    plant(draw, {646, 191}, 1.9f);
    plant(draw, {1119, 190}, 1.35f);
    shape(draw, {{1110, 176}, {1152, 177}, {1167, 229}, {1127, 230}}, 0x876545);
    shape(draw, {{1116, 182}, {1149, 182}, {1161, 224}, {1129, 225}}, 0x293b31);
    rule(draw, {1132, 212}, {1152, 212}, 1.7f, rgb(0xe3c890));
    rule(draw, {1129, 205}, {1146, 205}, 1.2f, rgb(0xcaab71));
    rule(draw, {1126, 197}, {1141, 197}, 1.1f, rgb(0xcaab71));
    outline(draw, print, rgb(0x73857a, .55f));
}

Vec2 tileCenter(GridPos position, const std::vector<std::string>& grid, Vec2 center, float tile) {
    const auto width = static_cast<float>(grid.front().size());
    const auto height = static_cast<float>(grid.size());
    return center + Vec2((position.x + .5f - width / 2) * tile,
                         (height / 2 - position.y - .5f) * tile);
}

void thumbnail(DrawNode* draw, const LevelConfig& level, const Rect& area, bool late) {
    rectangle(draw, area, rgb(late ? 0x1f3035 : 0x23342a));
    outline(draw, area, rgb(late ? 0x536f75 : 0x5f725e));
    constexpr float tile = 63.f;
    const auto& grid = level.grid;
    auto* map = DrawNode::create();
    map->setPosition({area.getMidX(), area.getMidY()});
    map->setScale(std::min((area.size.width - 24) / (tile * grid.front().size()),
                           (area.size.height - 24) / (tile * grid.size())));
    draw->addChild(map);
    room(map, grid, Vec2::ZERO, tile, late);
    for (std::size_t y = 0; y < grid.size(); ++y) {
        for (std::size_t x = 0; x < grid[y].size(); ++x) {
            const char cell = grid[y][x];
            if (cell == '#' || cell == '.') continue;
            const Vec2 at = tileCenter({static_cast<int>(x), static_cast<int>(y)}, grid, Vec2::ZERO, tile);
            rect(map, at.x - 23, at.y - 24, 46, 47, 0x334137);
            unsigned mark = 0xcab283;
            if (cell == 'H' || cell == 'K') mark = 0xc38d67;
            if (cell == 'A' || cell == 'S' || cell == 'D') mark = 0xe3d9b7;
            rect(map, at.x - 18, at.y - 12, 36, 29, mark);
            rect(map, at.x - 18, at.y - 15, 36, 3, 0x77765e);
        }
    }
    const auto spawn = tileCenter(level.spawn, grid, Vec2::ZERO, tile);
    oval(map, spawn, 25, 25, 0x344a3d);
    oval(map, spawn, 14, 14, 0xffe0a6);
}

void room(DrawNode* draw, const std::vector<std::string>& grid, Vec2 center, float tile, bool late) {
    const float width = tile * grid.front().size();
    const float height = tile * grid.size();
    const float left = center.x - width / 2;
    const float bottom = center.y - height / 2;
    rect(draw, left - 8, bottom - 10, width + 16, height + 14, 0x101b17);
    rect(draw, left - 4, bottom - 5, width + 8, height + 8, late ? 0x52645e : 0x625d4c);
    for (std::size_t y = 0; y < grid.size(); ++y) {
        for (std::size_t x = 0; x < grid[y].size(); ++x) {
            const Vec2 at = tileCenter({static_cast<int>(x), static_cast<int>(y)}, grid, center, tile);
            const float bx = at.x - tile / 2;
            const float by = at.y - tile / 2;
            if (grid[y][x] == '#') {
                rect(draw, bx, by, tile, tile, late ? 0x2c4048 : 0x334038);
                rect(draw, bx + 1, by + 9, tile - 2, tile - 18, late ? 0x455b5d : 0x53614e);
                rect(draw, bx + 1, by + tile - 9, tile - 2, 3, late ? 0x667a75 : 0x768069);
                rect(draw, bx, by + 6, tile, 3, 0x172622);
                rect(draw, bx + 6, by + 17, tile - 12, 1, late ? 0x8c9b91 : 0xadb097, .28f);
                for (int inset = 0; inset < 3; ++inset) {
                    const float px = bx + 7 + static_cast<float>(grain(static_cast<unsigned>(x) + inset, static_cast<unsigned>(y)) % 41);
                    rect(draw, px, by + 24.f + 8.f * inset, 11, 1, 0xa2a58d, .22f);
                }
            } else {
                const bool light = (x + y) % 2 == 0;
                const unsigned floor = late ? (light ? 0x7a8983 : 0x6c807b) : (light ? 0x968166 : 0x847257);
                rect(draw, bx, by, tile, tile, late ? 0x4d615b : 0x5d5040);
                rect(draw, bx + 1, by + 1, tile - 2, tile - 2, floor);
                rect(draw, bx + 2, by + tile - 3, tile - 4, 1, 0xd4c6a2, .24f);
                for (int fleck = 0; fleck < 12; ++fleck) {
                    const auto seed = grain(static_cast<unsigned>(x) * 17 + fleck, static_cast<unsigned>(y));
                    const float px = bx + 4 + static_cast<float>(seed % 47);
                    const float py = by + 4 + static_cast<float>((seed >> 9) % 47);
                    rect(draw, px, py, fleck % 4 == 0 ? 4 : 1.6f, 1, fleck % 2 ? 0xe2d2ad : 0x4b473c, .18f);
                }
            }
        }
    }
}

void fixture(DrawNode* draw, Vec2 at, float tile, StationKind kind) {
    const float half = tile / 2 - 4.0f;
    const float left = at.x - half;
    const float bottom = at.y - 25.f;
    rect(draw, left + 1, bottom - 4, half * 2, 52, 0x192621, .68f);
    rect(draw, left, bottom, half * 2, 52, 0x2c3a32);
    rect(draw, left + 1, at.y - 15, half * 2 - 2, 34, 0x55665a);
    rect(draw, left + 1, at.y + 17, half * 2 - 2, 10, 0x36473d);
    rect(draw, left + 1, at.y + 26, half * 2 - 2, 1, 0x9c9b75, .72f);
    rect(draw, left + 2, bottom + 3, half * 2 - 4, 14, 0x26342d);

    switch (kind) {
    case StationKind::LettuceSupply:
    case StationKind::TomatoSupply:
    case StationKind::ChickenSupply:
        rect(draw, left + 5, at.y - 9, half * 2 - 10, 25, 0x765e42);
        rect(draw, left + 7, at.y - 6, half * 2 - 14, 18, 0x493e30);
        rule(draw, {left + 6, at.y - 8}, {at.x + half - 6, at.y - 8}, 2, rgb(0xa98a58));
        break;
    case StationKind::Cutting:
        rect(draw, at.x - 19, at.y - 10, 38, 24, 0xab8758);
        rect(draw, at.x - 16, at.y - 8, 31, 18, 0xc49f6d);
        rule(draw, at + Vec2(-13, -5), at + Vec2(6, -5), 1, rgb(0x91734f));
        rule(draw, at + Vec2(-6, -4), at + Vec2(12, 9), 4, rgb(0xc8c9ad));
        rule(draw, at + Vec2(-12, -7), at + Vec2(-6, -4), 4, rgb(0x333f34));
        break;
    case StationKind::Heating:
        rect(draw, at.x - 23, at.y - 10, 46, 24, 0x363f37);
        oval(draw, at + Vec2(0, 2), 30, 22, 0x1c2924);
        oval(draw, at + Vec2(0, 2), 24, 17, 0x8c9784);
        oval(draw, at + Vec2(0, 2), 20, 13, 0x2b382f);
        rule(draw, at + Vec2(9, -2), at + Vec2(22, -7), 3, rgb(0xb1ac8e));
        oval(draw, at + Vec2(-19, -6), 3, 3, 0xe5a567);
        break;
    case StationKind::PlateSupply:
        plate(draw, at + Vec2(-5, 1), .77f);
        plate(draw, at + Vec2(5, 5), .77f);
        break;
    case StationKind::Plating:
        rect(draw, at.x - 19, at.y - 8, 38, 22, 0x798e77);
        plate(draw, at + Vec2(0, 4), .75f);
        break;
    case StationKind::Counter:
        rect(draw, at.x - 20, at.y - 8, 40, 24, 0xad8c60);
        rule(draw, at + Vec2(-16, 6), at + Vec2(16, 6), 1, rgb(0xd2b781));
        rule(draw, at + Vec2(-12, -2), at + Vec2(12, -2), 1, rgb(0x7c6a4c));
        break;
    case StationKind::Serving:
        rect(draw, at.x - 20, at.y - 10, 40, 23, 0x818c72);
        oval(draw, at + Vec2(0, 0), 28, 10, 0x9c865d);
        oval(draw, at + Vec2(0, 3), 22, 14, 0xd2b478);
        oval(draw, at + Vec2(0, 11), 5, 4, 0xe7cb92);
        rule(draw, at + Vec2(-12, -2), at + Vec2(12, -2), 2, rgb(0x6e6049));
        break;
    case StationKind::Trash:
        shape(draw, {at + Vec2(-12, 10), at + Vec2(12, 10),
                     at + Vec2(9, -10), at + Vec2(-9, -10)}, 0x354c44);
        oval(draw, at + Vec2(0, 10), 27, 8, 0xa0ad8d);
        for (float x : {-6.f, 0.f, 6.f}) {
            rule(draw, at + Vec2(x, -7), at + Vec2(x, 6), 1.5f, rgb(0x7a907d));
        }
        break;
    }
}

void target(DrawNode* draw, Vec2 at, float tile) {
    const float side = tile / 2 - 2;
    outline(draw, {at.x - side, at.y - side, 2 * side, 2 * side}, rgb(0xf2ca84, .65f));
    for (float x : {-1.f, 1.f}) {
        for (float y : {-1.f, 1.f}) {
            const auto tip = at + Vec2(x, y) * side;
            rule(draw, tip, tip - Vec2(x * 9.f, 0), 2.4f, rgb(0xffd084));
            rule(draw, tip, tip - Vec2(0, y * 9.f), 2.4f, rgb(0xffd084));
        }
    }
}

void ingredient(DrawNode* draw, Vec2 at, const Ingredient& value, float scale) {
    const auto p = [at, scale](float x, float y) { return at + Vec2(x, y) * scale; };
    oval(draw, p(0, -5), 24 * scale, 10 * scale, 0x1c2822, .65f);
    if (value.state == IngredientState::Burnt) {
        shape(draw, {p(-10, -3), p(-7, 7), p(4, 8), p(11, 2), p(8, -6), p(-4, -8)}, 0x2f2924);
        oval(draw, p(-4, 2), 4 * scale, 3 * scale, 0xa45a43);
        oval(draw, p(6, -3), 4 * scale, 2 * scale, 0x93624b);
        return;
    }
    if (value.kind == IngredientKind::Chicken) {
        const bool cooked = value.state == IngredientState::Cooked;
        shape(draw, {p(-11, 0), p(-7, 8), p(5, 7), p(11, 2), p(8, -6), p(-5, -8)},
              cooked ? 0xcf8a50 : 0xe39f91);
        shape(draw, {p(-7, 2), p(-4, 6), p(6, 5), p(8, 1), p(-1, 0)}, cooked ? 0xefb16a : 0xf5c3ab);
        if (cooked) {
            for (float x : {-5.f, 0.f, 5.f}) rule(draw, p(x - 2, -4), p(x + 2, 3), 1.3f * scale, rgb(0x814d31));
        } else if (value.state == IngredientState::Chopped) {
            rule(draw, p(-6, 1), p(7, -3), 1.25f * scale, rgb(0x9c544a));
        }
        return;
    }
    if (value.kind == IngredientKind::Tomato) {
        oval(draw, p(-2, 0), 18 * scale, 16 * scale, 0xcb5c4b);
        oval(draw, p(4, 1), 14 * scale, 14 * scale, 0xe47558);
        if (value.state == IngredientState::Chopped) {
            oval(draw, p(3, 1), 9 * scale, 9 * scale, 0xf5a387);
            oval(draw, p(4, 3), 1.7f * scale, 1.7f * scale, 0xffdeb2);
            oval(draw, p(1, 0), 1.7f * scale, 1.7f * scale, 0xffdeb2);
        } else {
            shape(draw, {p(-5, 6), p(0, 7), p(1, 11), p(3, 7), p(8, 7), p(3, 4)}, 0x637b48);
            oval(draw, p(-5, 2), 4 * scale, 3 * scale, 0xfdb28d);
        }
        return;
    }
    shape(draw, {p(-11, -1), p(-8, 6), p(-2, 5), p(2, 9), p(8, 7), p(11, 2), p(7, -7), p(-4, -8)},
          0x668953);
    shape(draw, {p(-7, 0), p(-5, 5), p(1, 3), p(5, 7), p(8, 4), p(4, -5), p(-2, -5)}, 0x9bb869);
    rule(draw, p(-4, -5), p(5, 4), .9f * scale, rgb(0xc7c886));
    if (value.state == IngredientState::Chopped) {
        rule(draw, p(-7, 1), p(5, -4), 1.2f * scale, rgb(0x4e733e));
    }
}

void object(DrawNode* draw, Vec2 at, const Item& item, float scale) {
    if (item.kind == ItemKind::Ingredient) ingredient(draw, at, item.ingredient, scale);
    if (item.kind != ItemKind::Plate) return;
    plate(draw, at, scale);
    const auto count = static_cast<float>(item.plateContents.size());
    for (std::size_t i = 0; i < item.plateContents.size(); ++i) {
        const float x = (static_cast<float>(i) + .5f - count / 2) * 10 * scale;
        ingredient(draw, at + Vec2(x, 1), item.plateContents[i], scale * .48f);
    }
}

Vec2 facingVector(Direction direction) {
    switch (direction) {
    case Direction::Down: return {0, -1};
    case Direction::Left: return {-1, 0};
    case Direction::Right: return {1, 0};
    default: return {0, 1};
    }
}

void chef(DrawNode* draw, Vec2 at, Direction facing, const Item& held) {
    const auto front = facingVector(facing);
    const Vec2 side(-front.y, front.x);
    oval(draw, at + Vec2(0, -15), 41, 19, 0x1c2822, .64f);
    oval(draw, at + Vec2(-7, -16), 8, 9, 0x26392f);
    oval(draw, at + Vec2(7, -16), 8, 9, 0x26392f);
    oval(draw, at + Vec2(0, -8), 33, 20, 0x405c49);
    const float turn = 4 * front.x;
    oval(draw, at + Vec2(turn, -9), 17, 15, 0xb6a183);
    rect(draw, at.x + turn - 5, at.y - 14, 10, 6, 0xd6c099);
    oval(draw, at + Vec2(turn * .65f, 1), 20, 20, 0xcb9270);
    if (facing != Direction::Up) {
        oval(draw, at + Vec2(turn - 2.6f, -1), 2.1f, 2.1f, 0x373a30);
        oval(draw, at + Vec2(turn + 3.7f, -1), 2.1f, 2.1f, 0x373a30);
    }
    oval(draw, at + Vec2(-7, 12), 13, 13, 0xe6d8bb);
    oval(draw, at + Vec2(0, 15), 15, 15, 0xf1e4c8);
    oval(draw, at + Vec2(8, 12), 12, 12, 0xf0e6cb);
    rect(draw, at.x - 10, at.y + 5, 20, 7, 0xe1cfad);
    rect(draw, at.x - 10, at.y + 6, 20, 2, 0xf9edd0);
    const auto arrow = at + front * 29;
    shape(draw, {arrow, arrow - front * 8 + side * 5, arrow - front * 8 - side * 5}, 0xffce81);
    if (held.kind != ItemKind::None) {
        const Vec2 badge = at + Vec2(21, -14);
        oval(draw, badge, 29, 23, 0x253830);
        object(draw, badge, held, .82f);
    }
}

} // namespace kitchen::art
