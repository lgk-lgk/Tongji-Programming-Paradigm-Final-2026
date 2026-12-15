#include "Shared/GameContract.h"

#include <iostream>
#include <type_traits>

static_assert(std::is_abstract_v<kitchen::IGameSession>);
static_assert(std::has_virtual_destructor_v<kitchen::IGameSession>);
static_assert(kitchen::kCutMs == 2000);
static_assert(kitchen::kCookMs == 5000);
static_assert(kitchen::kBurnAfterCookMs == 4000);
static_assert(kitchen::kMaxActiveOrders == 3);

int main() {
    const kitchen::GameSnapshot snapshot;
    const kitchen::CommandResult result;
    if (snapshot.phase != kitchen::GamePhase::NotStarted ||
        snapshot.player.held.kind != kitchen::ItemKind::None ||
        result.code != kitchen::ResultCode::Ok || result.changed || !result.events.empty()) {
        std::cerr << "Unexpected defaults in the shared contract\n";
        return 1;
    }
    std::cout << "Shared contract OK\n";
}
