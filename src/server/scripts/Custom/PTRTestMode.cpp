////////////////////////////////////////////////////////////////////////////////
//
// PTR Test Mode
//
// Isolated, reversible module. Prepares a character for level-90 testing
// exactly once (level 90 + a starter epic gear set), gated entirely behind
// the "PTR.TestMode.Enable" config option. When that option is off, this
// file does nothing at all - no hooks fire any logic, no queries run.
//
// Hook used: PlayerScript::OnLogin (fires on every real, fully-loaded login,
// unlike OnCreate which in this fork's HandleCharCreateOpcode runs against a
// transient Player object mid-async-save - see CharacterHandler.cpp:791-816).
// A persistent DB marker (`character_ptr_prepared`, characters DB) makes the
// preparation strictly one-time per character guid: a deleted-and-recreated
// character gets a new guid and is therefore eligible again automatically.
//
// To remove this feature entirely: see PTRTestMode-uninstall instructions in
// the accompanying chat message. This file, its two DB tables, and the two
// config keys are the ONLY things this feature touches - no other core file
// is modified except the one-line registration in ScriptLoader.cpp.
//
////////////////////////////////////////////////////////////////////////////////

#include "ScriptPCH.h"
#include "Mail.h"
#include "Chat.h"
#include <algorithm>

namespace
{
    const uint8 PTR_TARGET_LEVEL = 90;

    // Dark Portal (Blasted Lands phase), so a freshly-prepared PTR character
    // lands right at the gateway into Draenor instead of their race's normal
    // starting zone. Coordinates confirmed live via .gps at this exact spot.
    const uint32 PTR_START_MAP = 1190;
    const float  PTR_START_X   = -11744.974609f;
    const float  PTR_START_Y   = -3177.695068f;
    const float  PTR_START_Z   = -18.385204f;
    const float  PTR_START_O   = 3.552744f;

    // Hexweave Bag: 30 slots, general purpose (BagFamily 0) - the largest normal bag in 6.2.3.
    // The first version handed out Otherworldly Bags (54445, 36 slots), which turned out to be
    // enchanting-only bags (BagFamily 64) that can't hold normal items.
    const uint32 PTR_BAG_ITEM_ENTRY        = 114821;
    const uint32 PTR_OLD_ENCHANT_BAG_ENTRY = 54445;
    const uint32 PTR_BAG_COUNT             = 4;
    const int64  PTR_GOLD_COPPER    = 10000 * 10000; // 10,000 gold (money is stored in copper)

    /// Free mounts every PTR character gets, taught straight into the mount
    /// collection (learning the mount spell is what the reins item itself does).
    /// Corrupted Gladiator's Proto-Drake (262027) was requested but is a BfA
    /// spell absent from 6.2.3's Spell.dbc (max id 205651), so the client could
    /// not show it - Plagued Proto-Drake is the closest 6.2.3 look-alike.
    const uint32 PTR_FREE_MOUNT_SPELLS[] =
    {
        72286,  // Invincible (item 50818, Invincible's Reins)
        60021   // Plagued Proto-Drake
    };

    /// Runs on every login (not tied to the one-time preparation flag) so
    /// characters prepared before this was added - and Hunters, who skip the
    /// rest of PTR preparation - get the mounts too. No-op once known.
    void GrantPTRFreeMounts(Player* p_Player)
    {
        for (uint32 l_SpellId : PTR_FREE_MOUNT_SPELLS)
        {
            if (p_Player->HasSpell(l_SpellId) || !sSpellMgr->GetSpellInfo(l_SpellId))
                continue;

            p_Player->learnSpell(l_SpellId, false);

            TC_LOG_INFO("scripts.ptr", "[PTRTestMode] Taught free mount spell %u to %s (guid %u).",
                l_SpellId, p_Player->GetName(), p_Player->GetGUIDLow());
        }
    }

    /// No class trainer on this server sells Dual Talent Specialization, so nobody could switch between a
    /// questing and a dungeon spec. PTR characters get the second spec plus the two spec switch spells
    /// (the talent UI's "Activate" casts them) on every login - a no-op once they have it.
    const uint8  PTR_DUAL_SPEC_MIN_LEVEL = 10;
    const uint32 PTR_SPEC_SWITCH_SPELLS[] =
    {
        63644,  // Activate Primary Spec
        63645   // Activate Secondary Spec
    };

    void GrantPTRDualSpec(Player* p_Player)
    {
        if (p_Player->getLevel() < PTR_DUAL_SPEC_MIN_LEVEL)
            return;

        if (p_Player->GetSpecsCount() < MAX_TALENT_SPECS)
        {
            p_Player->UpdateSpecCount(MAX_TALENT_SPECS);

            TC_LOG_INFO("scripts.ptr", "[PTRTestMode] Unlocked dual specialization for %s (guid %u).",
                p_Player->GetName(), p_Player->GetGUIDLow());
        }

        for (uint32 l_SpellId : PTR_SPEC_SWITCH_SPELLS)
        {
            if (!p_Player->HasSpell(l_SpellId) && sSpellMgr->GetSpellInfo(l_SpellId))
                p_Player->learnSpell(l_SpellId, false);
        }
    }

    /// Self-healing repair pass: the very first version of the gear table
    /// (before this was fixed) handed Paladins/Shamans a Fist Weapon and
    /// Death Knights a Staff - both illegal for those classes, so the item
    /// silently sat unequipped in the backpack. This runs on EVERY login
    /// while PTR mode is enabled, independent of the one-time `prepared`
    /// flag, so already-affected characters get auto-corrected without
    /// needing a GM to hand-fix them. It is self-limiting: once a character
    /// no longer owns the bad item, HasItemCount is false and this is a
    /// single no-op DB check per login.
    struct LegacyBadItemFix
    {
        uint32 BadItemEntry;
        uint32 ReplacementItemEntry;
        uint8  ReplacementSlot;
        std::vector<uint8> AffectedClasses;
    };

    void RepairKnownBadGear(Player* p_Player)
    {
        static const LegacyBadItemFix s_Fixes[] =
        {
            { 105430, 105460, EQUIPMENT_SLOT_MAINHAND, { CLASS_PALADIN, CLASS_SHAMAN } }, // Fist Weapon -> 1H Sword
            { 105475, 105555, EQUIPMENT_SLOT_MAINHAND, { CLASS_DEATH_KNIGHT } },           // Staff -> 2H Mace
        };

        for (LegacyBadItemFix const& l_Fix : s_Fixes)
        {
            bool l_ClassAffected = std::find(l_Fix.AffectedClasses.begin(), l_Fix.AffectedClasses.end(),
                p_Player->getClass()) != l_Fix.AffectedClasses.end();

            if (!l_ClassAffected)
                continue;

            if (!p_Player->HasItemCount(l_Fix.BadItemEntry, 1, true))
                continue;

            p_Player->DestroyItemCount(l_Fix.BadItemEntry, 1, true, true);

            uint16 l_Dest = 0;
            if (p_Player->CanEquipNewItem(l_Fix.ReplacementSlot, l_Dest, l_Fix.ReplacementItemEntry, false) == EQUIP_ERR_OK)
                p_Player->EquipNewItem(l_Dest, l_Fix.ReplacementItemEntry, true);
            else
                p_Player->StoreNewItemInBestSlots(l_Fix.ReplacementItemEntry, 1);

            TC_LOG_INFO("scripts.ptr", "[PTRTestMode] Auto-repaired %s (guid %u): removed illegal item %u, granted %u.",
                p_Player->GetName(), p_Player->GetGUIDLow(), l_Fix.BadItemEntry, l_Fix.ReplacementItemEntry);
        }
    }

    bool IsAlreadyPrepared(uint32 p_GuidLow)
    {
        QueryResult l_Result = CharacterDatabase.PQuery(
            "SELECT 1 FROM character_ptr_prepared WHERE guid = %u", p_GuidLow);
        return l_Result != nullptr;
    }

    void MarkPrepared(uint32 p_GuidLow)
    {
        CharacterDatabase.PExecute(
            "INSERT INTO character_ptr_prepared (guid) VALUES (%u)", p_GuidLow);
    }

    /// Grants the character's PTR starter gear (shared armor pieces + their
    /// class's weapon entries from `character_ptr_gear_template`, WORLD db).
    /// Equips when a slot is free, otherwise stores in bags, otherwise mails
    /// the item rather than silently dropping it - matches the safe fallback
    /// required for a PTR convenience feature.
    /// Forces an item into a specific equipment slot, displacing whatever is
    /// already there. Needed because StoreNewItemInBestSlots() only equips
    /// into a FREE slot - a fresh character already has default starting
    /// gear occupying most equipment slots, so without this the new PTR
    /// item silently lands in the backpack instead of visibly replacing it.
    ///
    /// The old item is DESTROYED rather than relocated to a bag slot: an
    /// earlier version tried to move it into the backpack via
    /// CanStoreItem/MoveItemToInventory, but calling that repeatedly across
    /// many slots in the same pass raced against the engine's own inventory
    /// bookkeeping ("VisualizeItem duplicate item ptr" in Errors.log) and
    /// caused some items to vanish outright. A worthless level-1 starting
    /// item is not worth preserving on a PTR test character, so removing it
    /// outright is both simpler and safe.
    bool ForceEquip(Player* p_Player, uint32 p_ItemEntry, uint8 p_TargetSlot)
    {
        if (p_Player->GetItemByPos(INVENTORY_SLOT_BAG_0, p_TargetSlot))
            p_Player->DestroyItem(INVENTORY_SLOT_BAG_0, p_TargetSlot, true);

        uint16 l_Dest = 0;
        if (p_Player->CanEquipNewItem(p_TargetSlot, l_Dest, p_ItemEntry, false) != EQUIP_ERR_OK)
            return false;

        return p_Player->EquipNewItem(l_Dest, p_ItemEntry, true) != nullptr;
    }

    void GrantPTRGear(Player* p_Player)
    {
        QueryResult l_Result = WorldDatabase.PQuery(
            "SELECT item_entry, slot_hint FROM character_ptr_gear_template WHERE class = 0 OR class = %u",
            p_Player->getClass());

        if (!l_Result)
        {
            TC_LOG_ERROR("scripts.ptr", "[PTRTestMode] No gear template rows found for class %u (guid %u) - "
                "character_ptr_gear_template may be missing or empty. Skipping gear grant.",
                p_Player->getClass(), p_Player->GetGUIDLow());
            return;
        }

        std::vector<uint32> l_MailedItems;

        do
        {
            Field* l_Fields = l_Result->Fetch();
            uint32 l_ItemEntry = l_Fields[0].GetUInt32();
            uint8 l_SlotHint = l_Fields[1].GetUInt8();

            ItemTemplate const* l_ItemProto = sObjectMgr->GetItemTemplate(l_ItemEntry);
            if (!l_ItemProto)
            {
                TC_LOG_ERROR("scripts.ptr", "[PTRTestMode] character_ptr_gear_template references non-existent "
                    "item %u, skipped.", l_ItemEntry);
                continue;
            }

            if (l_SlotHint != 255 && ForceEquip(p_Player, l_ItemEntry, l_SlotHint))
                continue;

            if (p_Player->StoreNewItemInBestSlots(l_ItemEntry, 1))
                continue;

            // Inventory full / item can't be stored right now - do not
            // silently drop it, mail it instead.
            l_MailedItems.push_back(l_ItemEntry);
        } while (l_Result->NextRow());

        if (!l_MailedItems.empty())
        {
            SQLTransaction l_Trans = CharacterDatabase.BeginTransaction();
            MailSender l_Sender(MAIL_NORMAL, uint32(0), MAIL_STATIONERY_GM);
            MailDraft l_Draft("PTR Test Gear", "Your inventory was full when your PTR test gear was prepared. "
                "The remaining items are attached here.");

            for (uint32 l_ItemEntry : l_MailedItems)
            {
                if (Item* l_MailItem = Item::CreateItem(l_ItemEntry, 1, p_Player))
                {
                    l_MailItem->SaveToDB(l_Trans);
                    l_Draft.AddItem(l_MailItem);
                }
            }

            l_Draft.SendMailTo(l_Trans, MailReceiver(p_Player, p_Player->GetGUIDLow()), l_Sender);
            CharacterDatabase.CommitTransaction(l_Trans);

            TC_LOG_INFO("scripts.ptr", "[PTRTestMode] Mailed %u overflow gear item(s) to %s (guid %u) - inventory was full.",
                (uint32)l_MailedItems.size(), p_Player->GetName(), p_Player->GetGUIDLow());
        }
    }

    /// Fills the 4 bag-equipment slots (INVENTORY_SLOT_BAG_START..END-1) with
    /// a real 36-slot bag each, and grants a flat amount of gold. Uses
    /// ForceEquip for the bag slots for the same reason as gear: a fresh
    /// character's default bag slots are empty so this always succeeds, but
    /// staying consistent with the rest of the module keeps this safe even
    /// if a character already has a bag equipped there.
    /// Runs on every login for every character (new and existing): fills empty bag slots with a
    /// Hexweave Bag and swaps out the enchanting-only Otherworldly Bags from the first PTR version.
    /// An Otherworldly Bag that still holds items is left alone (swapping it would lose them).
    void EnsurePTRBags(Player* p_Player)
    {
        bool l_SkippedFullBag = false;

        for (uint8 l_Slot = INVENTORY_SLOT_BAG_START; l_Slot < INVENTORY_SLOT_BAG_START + PTR_BAG_COUNT; ++l_Slot)
        {
            if (Item* l_Bag = p_Player->GetItemByPos(INVENTORY_SLOT_BAG_0, l_Slot))
            {
                if (l_Bag->GetEntry() != PTR_OLD_ENCHANT_BAG_ENTRY)
                    continue; // a real bag the player chose - keep it

                if (l_Bag->ToBag() && !l_Bag->ToBag()->IsEmpty())
                {
                    l_SkippedFullBag = true;
                    continue;
                }

                p_Player->DestroyItem(INVENTORY_SLOT_BAG_0, l_Slot, true);
            }

            uint16 l_Dest = 0;
            if (p_Player->CanEquipNewItem(l_Slot, l_Dest, PTR_BAG_ITEM_ENTRY, false) == EQUIP_ERR_OK)
                p_Player->EquipNewItem(l_Dest, PTR_BAG_ITEM_ENTRY, true);
        }

        if (l_SkippedFullBag)
            ChatHandler(p_Player).SendSysMessage("|cffc8a24a[PTR]|r One of your Otherworldly Bags still holds items. "
                "Empty it and relog to swap it for a normal Hexweave Bag.");
    }

    void GrantPTRBagsAndGold(Player* p_Player)
    {
        EnsurePTRBags(p_Player);

        p_Player->ModifyMoney(PTR_GOLD_COPPER);

        TC_LOG_INFO("scripts.ptr", "[PTRTestMode] Granted bags + %u gold to %s (guid %u).",
            (uint32)(PTR_GOLD_COPPER / 10000), p_Player->GetName(), p_Player->GetGUIDLow());
    }

    void PrepareForPTR(Player* p_Player)
    {
        uint8 l_OldLevel = p_Player->getLevel();

        if (l_OldLevel != PTR_TARGET_LEVEL)
        {
            p_Player->GiveLevel(PTR_TARGET_LEVEL);
            p_Player->InitTalentForLevel();
            p_Player->SetUInt32Value(PLAYER_FIELD_XP, 0);
        }

        GrantPTRGear(p_Player);
        GrantPTRBagsAndGold(p_Player);

        // A fresh Hunter's starting pet is created before this hook ever
        // runs, and jumping straight from level 1 to 90 leaves its pet
        // action bar (Attack/Follow/Stay) stale on the client even though
        // GiveLevel() already syncs the pet's own level/stats server-side -
        // force a resend so the pet UI (and the Attack command) works.
        if (p_Player->GetPet())
            p_Player->PetSpellInitialize();

        p_Player->TeleportTo(PTR_START_MAP, PTR_START_X, PTR_START_Y, PTR_START_Z, PTR_START_O);

        MarkPrepared(p_Player->GetGUIDLow());

        TC_LOG_INFO("scripts.ptr", "[PTRTestMode] Prepared %s (guid %u, class %u): level %u -> %u, gear granted.",
            p_Player->GetName(), p_Player->GetGUIDLow(), p_Player->getClass(), l_OldLevel, PTR_TARGET_LEVEL);
    }
}

class playerScript_ptr_test_mode : public PlayerScript
{
public:
    playerScript_ptr_test_mode() : PlayerScript("playerScript_ptr_test_mode") { }

    void OnLogin(Player* p_Player) override
    {
        if (!sWorld->getBoolConfig(CONFIG_PTR_TEST_MODE_ENABLE))
            return;

        GrantPTRFreeMounts(p_Player); // every player, every login - see GrantPTRFreeMounts
        GrantPTRDualSpec(p_Player);   // every login too, so already-leveled characters (and Hunters) get it
        EnsurePTRBags(p_Player);      // every login, every character - see EnsurePTRBags

        // Hunter disabled for PTR test mode per direct request (pet
        // action-bar desync after the instant level-1 -> 90 jump). Hunters
        // are left completely untouched by this system - no level, gear,
        // bags, or gold - until re-enabled.
        if (p_Player->getClass() == CLASS_HUNTER)
            return;

        RepairKnownBadGear(p_Player); // runs every login, independent of the one-time flag below

        uint32 l_GuidLow = p_Player->GetGUIDLow();

        if (IsAlreadyPrepared(l_GuidLow))
            return;

        // "Brand new" means "still at their class's own starting level" -
        // Death Knights (and any other hero-start class) begin at
        // CONFIG_START_HEROIC_PLAYER_LEVEL (55 by default), not 1, so a
        // plain "level <= 1" check would wrongly treat a fresh Death Knight
        // as an "existing" character and skip it entirely.
        uint8 l_NormalStartLevel = uint8(sWorld->getIntConfig(CONFIG_START_PLAYER_LEVEL));
        uint8 l_HeroicStartLevel = uint8(sWorld->getIntConfig(CONFIG_START_HEROIC_PLAYER_LEVEL));
        uint8 l_CurrentLevel = p_Player->getLevel();

        bool l_IsBrandNewCharacter = (l_CurrentLevel <= l_NormalStartLevel) || (l_CurrentLevel <= l_HeroicStartLevel);
        bool l_BoostExistingEnabled = sWorld->getBoolConfig(CONFIG_PTR_TEST_MODE_BOOST_EXISTING);

        if (!l_IsBrandNewCharacter && !l_BoostExistingEnabled)
            return; // leave existing, already-leveled characters untouched unless explicitly opted in

        PrepareForPTR(p_Player);

        GrantPTRDualSpec(p_Player); // right away for freshly prepared level-90 characters
    }
};

void AddSC_ptr_test_mode()
{
    new playerScript_ptr_test_mode();
}
