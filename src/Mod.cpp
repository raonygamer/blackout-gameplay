#include <blackout/ModAPI.hpp>
#include "Features.hpp"

BLACKOUT_EXPORT bool BlackoutLoad(const blackout::ModAPI* api, const char* directory) {
    if (!api || api->Version != blackout::APIVersion || api->Size < sizeof(*api)) return false;
    if (!RegisterBlackOps(api, directory)) return false;
    return true;
}
