#pragma once

#include "Shared/GameContract.h"

#include <optional>

namespace kitchen::core {

struct StationPlacement {
    StationId id;
    StationKind kind;
    GridPos pos;
};

class GridMap {
public:
    static std::optional<GridMap> load(const std::vector<std::string>& grid,
                                       GridPos spawn, std::string& diagnostic);

    bool isFloor(GridPos pos) const;
    StationId stationAt(GridPos pos) const;
    const std::vector<std::string>& grid() const { return grid_; }
    const std::vector<StationPlacement>& stations() const { return stations_; }

private:
    bool contains(GridPos pos) const;
    bool allStationsReachable(GridPos spawn) const;

    std::vector<std::string> grid_;
    std::vector<std::vector<StationId>> stationIds_;
    std::vector<StationPlacement> stations_;
};

} // namespace kitchen::core
