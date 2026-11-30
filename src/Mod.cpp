#include <blackout/ModAPI.hpp>
#include "blackops/BlackOps.hpp"

BLACKOUT_EXPORT bool BlackoutLoad(const blackout::ModAPI* api, const char* directory) {
    if (!api || api->Version != blackout::APIVersion || api->Size < sizeof(*api)) return false;
    return gameplay::BlackOps::publish(*api, directory);
}
