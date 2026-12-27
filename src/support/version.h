#ifndef SUPPORT_VERSION
#define SUPPORT_VERSION

#include <string_view>

#ifndef SANDPIPER_VERSION
#define SANDPIPER_VERSION "26.12.0"
#endif

namespace sandpiper::support {
inline constexpr std::string_view VERSION = SANDPIPER_VERSION;

inline constexpr long CPP_VERSION = __cplusplus;

}  // namespace sandpiper::support
#endif
