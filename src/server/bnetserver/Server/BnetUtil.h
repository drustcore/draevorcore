// Small bnetserver-local utility, not present in Draenor-Core's shared Util.h
// (which only has the reverse direction, ByteArrayToHexStr). Kept local
// instead of touching shared/Utilities to avoid any risk to authserver/
// worldserver.
#pragma once
#include "Define.h"
#include <string>

void HexStrToByteArray(std::string const& str, uint8* out, bool reverse = false);
bool Utf8ToUpperOnlyLatin(std::string& utf8String);
