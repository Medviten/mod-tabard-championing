/*
 * Tabard championing for every faction tabard, in every dungeon (Cataclysm's championing, widened).
 *
 * Wearing a faction's tabard, each kill in a dungeon that isn't grey to you gives that faction reputation, on top of
 * whatever the creature already gives. The tabard's faction is its row in `mod_tabard_championing`, else the faction
 * the item requires reputation with (city, Outland and WHE race tabards). Tabards with WotLK's own championing aura
 * (Argent Crusade, Kirin Tor, ...) are left to the core, which credits them in level-80 dungeons.
 */

#include "Config.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "Formulas.h"
#include "KillRewarder.h"
#include "Log.h"
#include "Map.h"
#include "Player.h"
#include "ReputationMgr.h"
#include "ScriptMgr.h"
#include <unordered_map>

namespace
{
    bool s_enable = true;
    bool s_raids = false;
    bool s_useRequiredReputation = true;
    float s_repNormal = 5.0f;
    float s_repElite = 10.0f;
    float s_repBoss = 100.0f;
    std::unordered_map<uint32, uint32> s_tabardFactions; // item entry -> faction

    uint32 GetTabardFaction(Item const* tabard)
    {
        auto itr = s_tabardFactions.find(tabard->GetEntry());
        if (itr != s_tabardFactions.end())
            return itr->second;

        return s_useRequiredReputation ? tabard->GetTemplate()->RequiredReputationFaction : 0;
    }
}

class TabardChampioningWorld : public WorldScript
{
public:
    TabardChampioningWorld() : WorldScript("TabardChampioningWorld") { }

    void OnAfterConfigLoad(bool /*reload*/) override
    {
        s_enable = sConfigMgr->GetOption<bool>("TabardChampioning.Enable", true);
        s_raids = sConfigMgr->GetOption<bool>("TabardChampioning.Raids", false);
        s_useRequiredReputation = sConfigMgr->GetOption<bool>("TabardChampioning.UseRequiredReputation", true);
        s_repNormal = sConfigMgr->GetOption<float>("TabardChampioning.RepNormal", 5.0f);
        s_repElite = sConfigMgr->GetOption<float>("TabardChampioning.RepElite", 10.0f);
        s_repBoss = sConfigMgr->GetOption<float>("TabardChampioning.RepBoss", 100.0f);
    }

    void OnLoadCustomDatabaseTable() override
    {
        s_tabardFactions.clear();
        if (QueryResult result = WorldDatabase.Query("SELECT `item`, `faction` FROM `mod_tabard_championing`"))
        {
            do
            {
                Field* fields = result->Fetch();
                s_tabardFactions[fields[0].Get<uint32>()] = fields[1].Get<uint32>();
            } while (result->NextRow());
        }

        LOG_INFO("server.loading", ">> Loaded {} tabard championing factions", s_tabardFactions.size());
    }
};

class TabardChampioningPlayer : public PlayerScript
{
public:
    TabardChampioningPlayer() : PlayerScript("TabardChampioningPlayer", { PLAYERHOOK_ON_REWARD_KILL_REWARDER }) { }

    // Called once for each player the kill rewards (the whole group in reward range), like the core's kill reputation.
    void OnPlayerRewardKillRewarder(Player* player, KillRewarder* rewarder, bool /*isDungeon*/, float& /*rate*/) override
    {
        if (!s_enable || player->GetChampioningFaction())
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

        uint32 factionId = GetTabardFaction(tabard);
        FactionEntry const* faction = factionId ? sFactionStore.LookupEntry(factionId) : nullptr;
        if (!faction || !faction->CanHaveReputation())
            return;

        float base = victim->IsDungeonBoss() ? s_repBoss : (victim->isElite() ? s_repElite : s_repNormal);
        float rep = player->CalculateReputationGain(REPUTATION_SOURCE_KILL, victim->GetLevel(), base, factionId);
        sScriptMgr->OnPlayerGiveReputation(player, factionId, rep, REPUTATION_SOURCE_KILL);
        player->GetReputationMgr().ModifyReputation(faction, rep);
    }
};

void AddTabardChampioningScripts()
{
    new TabardChampioningWorld();
    new TabardChampioningPlayer();
}
