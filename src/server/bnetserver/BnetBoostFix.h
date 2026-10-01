// Forced first include for the bnetserver target only.
//
// shared/Common.h defines `#define vsnprintf _vsnprintf` for legacy MSVC
// compatibility. That macro corrupts boost::system's internal use of
// std::vsnprintf (boost/system/detail/snprintf.hpp) if Common.h has already
// been processed by the time boost/asio gets included in the same
// translation unit. Pulling boost/asio in first (via /FI on this header)
// lets its headers get fully preprocessed - and header-guarded - before
// Common.h's macro ever exists, without touching shared/Common.h itself.
#pragma once
#include <cstdio>
#include <cstdint>
#include <boost/asio.hpp>
#include <boost/optional.hpp>

// Draenor-Core's shared/Common.h predates TrinityCore's Optional<T> alias
// (introduced later upstream). Ported bnetserver code (PacketsCommon.h etc.)
// expects it as a bare global-scope name, so provide it here instead of
// touching shared/Common.h.
template <typename T>
using Optional = boost::optional<T>;

// shared/Common.h's EndianConvertReverse() is a confirmed no-op in this
// build (its TRINITY_ENDIAN branch selection doesn't fire correctly here -
// verified empirically: raw value == "post swap" value every time). Wherever
// bnetserver genuinely needs a real 16-bit byte swap (e.g. packing a port
// number into network byte order for the realm-list/join-response packets),
// use this explicit helper instead of relying on that macro.
inline uint16_t BnetSwap16(uint16_t val)
{
    return (uint16_t)((val << 8) | (val >> 8));
}
