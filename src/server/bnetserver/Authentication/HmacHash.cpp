/*
 * Copyright (C) 2008-2016 TrinityCore <http://www.trinitycore.org/>
 * Copyright (C) 2005-2009 MaNGOS <http://getmangos.com/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "HmacHash.h"
#include "BigNumber.h"
#include "Common.h"
#include "Errors.h"

template<HashCreateFn HashCreator, uint32 DigestLength>
HmacHash<HashCreator, DigestLength>::HmacHash(uint32 len, uint8 const* seed)
{
#if OPENSSL_VERSION_NUMBER < 0x10100000L
    HMAC_CTX_init(&_ctx);
    HMAC_Init_ex(&_ctx, seed, len, HashCreator(), NULL);
#else
    _ctx = HMAC_CTX_new();
    HMAC_Init_ex(_ctx, seed, len, HashCreator(), NULL);
#endif
    memset(_digest, 0, DigestLength);
}

template<HashCreateFn HashCreator, uint32 DigestLength>
HmacHash<HashCreator, DigestLength>::~HmacHash()
{
#if OPENSSL_VERSION_NUMBER < 0x10100000L
    HMAC_CTX_cleanup(&_ctx);
#else
    HMAC_CTX_free(_ctx);
#endif
}

template<HashCreateFn HashCreator, uint32 DigestLength>
void HmacHash<HashCreator, DigestLength>::UpdateData(const std::string &str)
{
#if OPENSSL_VERSION_NUMBER < 0x10100000L
    HMAC_Update(&_ctx, (uint8 const*)str.c_str(), str.length());
#else
    HMAC_Update(_ctx, (uint8 const*)str.c_str(), str.length());
#endif
}

template<HashCreateFn HashCreator, uint32 DigestLength>
void HmacHash<HashCreator, DigestLength>::UpdateData(const uint8* data, size_t len)
{
#if OPENSSL_VERSION_NUMBER < 0x10100000L
    HMAC_Update(&_ctx, data, len);
#else
    HMAC_Update(_ctx, data, len);
#endif
}

template<HashCreateFn HashCreator, uint32 DigestLength>
void HmacHash<HashCreator, DigestLength>::Finalize()
{
    uint32 length = 0;
#if OPENSSL_VERSION_NUMBER < 0x10100000L
    HMAC_Final(&_ctx, _digest, &length);
#else
    HMAC_Final(_ctx, _digest, &length);
#endif
    ASSERT(length == DigestLength);
}

template<HashCreateFn HashCreator, uint32 DigestLength>
uint8* HmacHash<HashCreator, DigestLength>::ComputeHash(BigNumber* bn)
{
#if OPENSSL_VERSION_NUMBER < 0x10100000L
    HMAC_Update(&_ctx, bn->AsByteArray(), bn->GetNumBytes());
#else
    HMAC_Update(_ctx, bn->AsByteArray(), bn->GetNumBytes());
#endif
    Finalize();
    return _digest;
}

template class HmacHash<EVP_sha1, SHA_DIGEST_LENGTH>;
template class HmacHash<EVP_sha256, SHA256_DIGEST_LENGTH>;
