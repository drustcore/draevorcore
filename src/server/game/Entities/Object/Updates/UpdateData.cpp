////////////////////////////////////////////////////////////////////////////////
//
// Project-Hellscream https://hellscream.org
// Copyright (C) 2018-2020 Project-Hellscream-6.2
// Discord https://discord.gg/CWCF3C9
//
////////////////////////////////////////////////////////////////////////////////

#include "Common.h"
#include "ByteBuffer.h"
#include "WorldPacket.h"
#include "UpdateData.h"
#include "Log.h"
#include "Opcodes.h"
#include "World.h"
#include "zlib.h"

UpdateData::UpdateData(uint16 map) : m_map(map), m_blockCount(0)
{
}

void UpdateData::AddOutOfRangeGUID(std::set<uint64>& guids)
{
    m_outOfRangeGUIDs.insert(guids.begin(), guids.end());
}

void UpdateData::AddOutOfRangeGUID(uint64 guid)
{
    m_outOfRangeGUIDs.insert(guid);
}

void UpdateData::AddUpdateBlock(const ByteBuffer &block)
{
    m_data.append(block);
    m_blockEnds.push_back(m_data.wpos());
    ++m_blockCount;
}

/// ServerPktHeader (WorldSocket.cpp) sends the packet size in 19 bits, so a packet of 512 KB or more reaches the
/// client truncated and it crashes reading the update (ERROR #132, seen with ~2400 objects in view at Frostwall).
/// Blocks beyond this much data go into further packets.
static uint32 const MaxPacketDataSize = 256 * 1024;

bool UpdateData::BuildPacket(WorldPacket* p_Packet)
{
    ASSERT(p_Packet->empty());                                // shouldn't happen

    if (!HasData())
        return false;

    WritePacket(p_Packet, m_blockCount, true, m_data.wpos() ? m_data.contents() : nullptr, m_data.wpos());
    return true;
}

bool UpdateData::BuildPackets(std::list<WorldPacket>& p_Packets)
{
    if (!HasData())
        return false;

    if (m_data.wpos() <= MaxPacketDataSize)
    {
        p_Packets.emplace_back();
        return BuildPacket(&p_Packets.back());
    }

    uint32 l_Start = 0;
    uint32 l_Block = 0;
    while (l_Block < m_blockEnds.size())
    {
        /// At least one block per packet, then as many as fit
        uint32 l_Count = 1;
        while (l_Block + l_Count < m_blockEnds.size() && m_blockEnds[l_Block + l_Count] - l_Start <= MaxPacketDataSize)
            ++l_Count;

        uint32 l_End = m_blockEnds[l_Block + l_Count - 1];

        /// The out of range GUIDs go with the first part, so they are removed before anything new is created
        p_Packets.emplace_back();
        WritePacket(&p_Packets.back(), l_Count, l_Start == 0, m_data.contents() + l_Start, l_End - l_Start);

        l_Start = l_End;
        l_Block += l_Count;
    }

    return true;
}

void UpdateData::WritePacket(WorldPacket* p_Packet, uint32 p_BlockCount, bool p_WithOutOfRange, uint8 const* p_Data, uint32 p_Size) const
{
    bool l_HasOutOfRange = p_WithOutOfRange && !m_outOfRangeGUIDs.empty();

    p_Packet->Initialize(SMSG_UPDATE_OBJECT, 4 + 2 + 1 + (l_HasOutOfRange ? (2 + 4 + (m_outOfRangeGUIDs.size() * (16 + 2))) : 0) + 4 + p_Size + 4);
    *p_Packet << uint32(p_BlockCount);
    *p_Packet << uint16(m_map);

    if (p_Packet->WriteBit(l_HasOutOfRange))
    {
        p_Packet->FlushBits();

        *p_Packet << uint16(0);
        *p_Packet << uint32(m_outOfRangeGUIDs.size());
        
        for (std::set<uint64>::const_iterator i = m_outOfRangeGUIDs.begin(); i != m_outOfRangeGUIDs.end(); ++i)
            p_Packet->appendPackGUID(*i);
    }
    else
        p_Packet->FlushBits();

    *p_Packet << uint32(p_Size);

    if (p_Size)
        p_Packet->append(p_Data, p_Size);
}

void UpdateData::Clear()
{
    m_data.clear();
    m_blockEnds.clear();
    m_outOfRangeGUIDs.clear();
    m_blockCount = 0;
    m_map = 0;
}

