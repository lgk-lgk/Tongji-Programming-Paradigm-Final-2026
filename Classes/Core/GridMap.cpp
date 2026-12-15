#include "Core/GridMap.h"

#include "Core/CoreTypes.h"

#include <array>
#include <queue>
#include <set>

namespace kitchen::core {
namespace {

constexpr std::array<GridPos, 4> kNeighbors{{{0, -1}, {0, 1}, {-1, 0}, {1, 0}}};
constexpr std::size_t kRequiredStationKinds = 10;

std::optional<StationKind> stationKind(char cell) {
    switch (cell) {
    case 'L': return StationKind::LettuceSupply;
    case 'T': return StationKind::TomatoSupply;
    case 'C': return StationKind::ChickenSupply;
    case 'K': return StationKind::Cutting;
    case 'H': return StationKind::Heating;
    case 'D': return StationKind::PlateSupply;
    case 'A': return StationKind::Plating;
    case 'W': return StationKind::Counter;
    case 'S': return StationKind::Serving;
    case 'X': return StationKind::Trash;
    default: return std::nullopt;
    }
}

} // namespace

std::optional<GridMap> GridMap::load(const std::vector<std::string>& grid,
                                     GridPos spawn, std::string& diagnostic) {
    const auto coordinateLimit = static_cast<std::size_t>(std::numeric_limits<int>::max());
    if (grid.empty() || grid.front().empty() ||
        grid.size() > coordinateLimit || grid.front().size() > coordinateLimit) {
        diagnostic = "The map must have nonzero dimensions representable as grid coordinates.";
        return std::nullopt;
    }

    GridMap map;
    const auto width = grid.front().size();
    std::set<StationKind> kinds;
    StationId nextId = 1;
    for (std::size_t y = 0; y < grid.size(); ++y) {
        if (grid[y].size() != width) {
            diagnostic = "All map rows must have the same width.";
            return std::nullopt;
        }
        map.stationIds_.emplace_back(width, kNoStation);
        for (std::size_t x = 0; x < width; ++x) {
            const char cell = grid[y][x];
            const bool outer = y == 0 || y == grid.size() - 1 || x == 0 || x == width - 1;
            if (outer && cell != '#') {
                diagnostic = "The outer border of the map must be walls.";
                return std::nullopt;
            }
            if (cell == '#' || cell == '.') {
                continue;
            }
            const auto kind = stationKind(cell);
            if (!kind) {
                diagnostic = "The map contains an unknown tile.";
                return std::nullopt;
            }
            if (nextId == kNoStation) {
                diagnostic = "The map contains more stations than StationId can represent.";
                return std::nullopt;
            }
            map.stationIds_[y][x] = nextId;
            map.stations_.push_back({nextId++, *kind,
                                     {static_cast<int>(x), static_cast<int>(y)}});
            kinds.insert(*kind);
        }
    }

    map.grid_ = grid;
    if (!map.isFloor(spawn)) {
        diagnostic = "The player must spawn on a floor tile.";
        return std::nullopt;
    }
    if (kinds.size() != kRequiredStationKinds) {
        diagnostic = "The map must contain all ten station types.";
        return std::nullopt;
    }
    if (!map.allStationsReachable(spawn)) {
        diagnostic = "At least one station has no neighboring floor reachable from the spawn.";
        return std::nullopt;
    }
    return map;
}

bool GridMap::contains(GridPos pos) const {
    return pos.x >= 0 && pos.y >= 0 && static_cast<std::size_t>(pos.y) < grid_.size() &&
           static_cast<std::size_t>(pos.x) < grid_[pos.y].size();
}

bool GridMap::isFloor(GridPos pos) const {
    return contains(pos) && grid_[pos.y][pos.x] == '.';
}

StationId GridMap::stationAt(GridPos pos) const {
    return contains(pos) ? stationIds_[pos.y][pos.x] : kNoStation;
}

bool GridMap::allStationsReachable(GridPos spawn) const {
    std::vector<std::vector<bool>> seen(grid_.size(), std::vector<bool>(grid_.front().size()));
    std::queue<GridPos> frontier;
    seen[spawn.y][spawn.x] = true;
    frontier.push(spawn);
    while (!frontier.empty()) {
        const auto current = frontier.front();
        frontier.pop();
        for (const auto delta : kNeighbors) {
            const auto next = add(current, delta);
            if (isFloor(next) && !seen[next.y][next.x]) {
                seen[next.y][next.x] = true;
                frontier.push(next);
            }
        }
    }

    return std::all_of(stations_.begin(), stations_.end(), [&](const StationPlacement& station) {
        return std::any_of(kNeighbors.begin(), kNeighbors.end(), [&](GridPos delta) {
            const auto neighbor = add(station.pos, delta);
            return contains(neighbor) && seen[neighbor.y][neighbor.x];
        });
    });
}

} // namespace kitchen::core
