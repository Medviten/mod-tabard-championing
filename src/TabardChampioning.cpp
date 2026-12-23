/*
 * Tabard championing for every faction tabard, in every dungeon and raid (Cataclysm's championing, widened).
 *
 * A character who turned it on (.championing on, or the WHE Options add-on) and wears a faction's tabard gets that
 * faction reputation for each kill in a dungeon or raid that isn't grey to them, on top of whatever the creature
 * already gives. The amounts default to Cataclysm 4.3.4's dungeon kills. The tabard's faction is its row in
 * `mod_tabard_championing`, else the faction the item requires reputation with (city, Outland and WHE race tabards);
 * those requirements are lifted, so anyone can buy and wear the tabards. Tabards with an equip spell (WotLK's
 * championing tabards: Argent Crusade, Kirin Tor, ...) are left to the core, which credits them in level-80 dungeons.
 */

#include "Chat.h"
#include "CommandScript.h"
#include "Config.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "Formulas.h"
#include "KillRewarder.h"
#include "Log.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ReputationMgr.h"
#include "ScriptMgr.h"
#include <unordered_map>

namespace
{
    bool s_enable = true;
    bool s_raids = true;
    bool s_useRequiredReputation = true;
    bool s_liftRequirements = true;
    float s_repTrash = 10.0f;
    float s_repBoss = 150.0f;
    float s_heroicRepTrash = 15.0f;
    float s_heroicRepBoss = 250.0f;
    float s_raidRepTrash = 15.0f;
    float s_raidRepBoss = 250.0f;
    std::unordered_map<uint32, uint32> s_tabardFactions; // item entry -> faction

    // Per character, in character_settings (needs EnablePlayerSettings = 1): index 0 = championing on. Off by default.
    std::string const SettingSource = "mod-tabard-championing";

    bool IsOn(Player* player)
    {
        return player->GetPlayerSetting(SettingSource, 0).IsEnabled();
    }

    float GetBaseReputation(Map const* map, Creature const* victim)
    {
        bool boss = victim->IsDungeonBoss();
        if (map->IsRaid())
            return boss ? s_raidRepBoss : s_raidRepTrash;
        if (map->IsHeroic())
            return boss ? s_heroicRepBoss : s_heroicRepTrash;
        return boss ? s_repBoss : s_repTrash;
    }
}

class TabardChampioningWorld : public WorldScript
{
public:
    TabardChampioningWorld() : WorldScript("TabardChampioningWorld", { WORLDHOOK_ON_AFTER_CONFIG_LOAD,
        WORLDHOOK_ON_BEFORE_WORLD_INITIALIZED }) { }

    void OnAfterConfigLoad(bool /*reload*/) override
    {
        s_enable = sConfigMgr->GetOption<bool>("TabardChampioning.Enable", true);
        s_raids = sConfigMgr->GetOption<bool>("TabardChampioning.Raids", true);
        s_useRequiredReputation = sConfigMgr->GetOption<bool>("TabardChampioning.UseRequiredReputation", true);
        s_liftRequirements = sConfigMgr->GetOption<bool>("TabardChampioning.LiftReputationRequirements", true);
        s_repTrash = sConfigMgr->GetOption<float>("TabardChampioning.RepTrash", 10.0f);
        s_repBoss = sConfigMgr->GetOption<float>("TabardChampioning.RepBoss", 150.0f);
        s_heroicRepTrash = sConfigMgr->GetOption<float>("TabardChampioning.HeroicRepTrash", 15.0f);
        s_heroicRepBoss = sConfigMgr->GetOption<float>("TabardChampioning.HeroicRepBoss", 250.0f);
        s_raidRepTrash = sConfigMgr->GetOption<float>("TabardChampioning.RaidRepTrash", 15.0f);
        s_raidRepBoss = sConfigMgr->GetOption<float>("TabardChampioning.RaidRepBoss", 250.0f);
    }

    // After the item templates load: which faction each tabard champions, and no reputation needed to buy or wear it.
    void OnBeforeWorldInitialized() override
    {
        if (!s_enable)
            return;

        std::unordered_map<uint32, uint32> table;
        if (QueryResult result = WorldDatabase.Query("SELECT `item`, `faction` FROM `mod_tabard_championing`"))
        {
            do
            {
                Field* fields = result->Fetch();
                table[fields[0].Get<uint32>()] = fields[1].Get<uint32>();
            } while (result->NextRow());
        }

        s_tabardFactions.clear();
        uint32 lifted = 0;
        for (ItemTemplate* proto : *sObjectMgr->GetItemTemplateStoreFast())
        {
            if (!proto || proto->InventoryType != INVTYPE_TABARD || proto->Spells[0].SpellId)
                continue;

            auto itr = table.find(proto->ItemId);
            uint32 faction = itr != table.end() ? itr->second : (s_useRequiredReputation ? proto->RequiredReputationFaction : 0);
            if (!faction)
                continue;

            s_tabardFactions[proto->ItemId] = faction;
            if (s_liftRequirements && proto->RequiredReputationFaction)
            {
                proto->RequiredReputationFaction = 0;
                proto->RequiredReputationRank = 0;
                ++lifted;
            }
        }

        LOG_INFO("server.loading", ">> Tabard championing: {} tabards, {} reputation requirements lifted",
            s_tabardFactions.size(), lifted);
    }
};

class TabardChampioningPlayer : public PlayerScript
{
public:
    TabardChampioningPlayer() : PlayerScript("TabardChampioningPlayer", { PLAYERHOOK_ON_REWARD_KILL_REWARDER }) { }

    // Called once for each player the kill rewards (the whole group in reward range), like the core's kill reputation.
    void OnPlayerRewardKillRewarder(Player* player, KillRewarder* rewarder, bool /*isDungeon*/, float& /*rate*/) override
    {
        if (!s_enable || player->GetChampioningFaction() || !IsOn(player))
            return;

        Map const* map = player->GetMap();
        if (!map->IsDungeon() || (map->IsRaid() && !s_raids))
            return;

        Creature* victim = rewarder->GetVictim() ? rewarder->GetVictim()->ToCreature() : nullptr;
        if (!victim || victim->IsReputationRewardDisabled() || victim->HasFlagsExtra(CREATURE_FLAG_EXTRA_NO_XP))
            return;

        if (victim->GetLevel() <= Acore::XP::GetGrayLevel(player->GetLevel()))
            return;

        Item* tabard = player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TABARD);
        if (!tabard)
            return;

        auto itr = s_tabardFactions.find(tabard->GetEntry());
        FactionEntry const* faction = itr != s_tabardFactions.end() ? sFactionStore.LookupEntry(itr->second) : nullptr;
        if (!faction || !faction->CanHaveReputation())
            return;

        float rep = player->CalculateReputationGain(REPUTATION_SOURCE_KILL, victim->GetLevel(),
            GetBaseReputation(map, victim), faction->ID);
        sScriptMgr->OnPlayerGiveReputation(player, faction->ID, rep, REPUTATION_SOURCE_KILL);
        player->GetReputationMgr().ModifyReputation(faction, rep);
    }
};

using namespace Acore::ChatCommands;

class TabardChampioningCommand : public CommandScript
{
public:
    TabardChampioningCommand() : CommandScript("TabardChampioningCommand") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable commandTable =
        {
            { "championing", HandleChampioning, SEC_PLAYER, Console::No },
        };
        return commandTable;
    }

    // .championing on|off|status. The WHEOptions add-on (WHE-common) matches the replies: keep their wording.
    static bool HandleChampioning(ChatHandler* handler, Optional<std::string_view> argument)
    {
        if (!s_enable)
        {
            handler->SendSysMessage("Tabard championing is not available on this realm.");
            return true;
        }

        Player* player = handler->GetPlayer();
        if (argument == "on" || argument == "off")
            player->UpdatePlayerSetting(SettingSource, 0, argument == "on" ? 1 : 0);
        else if (argument && argument != "status")
        {
            handler->SendSysMessage("Usage: .championing on|off|status");
            return true;
        }

        handler->PSendSysMessage("Tabard championing is {} for you.", IsOn(player) ? "on" : "off");
        return true;
    }
};

void AddTabardChampioningScripts()
{
    new TabardChampioningWorld();
    new TabardChampioningPlayer();
    new TabardChampioningCommand();
}
