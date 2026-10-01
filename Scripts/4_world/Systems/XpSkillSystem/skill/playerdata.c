// note: needs to be the same on the client
class PnvServerSkillData
{
    int EnergyWeapons;
    int Explosives;
    int Guns;
    int Lockpicking;
    int Medicine;
    int MeleeWeapons;
    int Repair;
    int Science;
    int Survival;
    int Unarmed;
    int Sneak;
    int Barter;
    int Speech;
    int skillPoints;
}

// note: needs to be the same on the client
class PnvServerSpecialData
{
    int strength        = 5;
    int perception      = 5;
    int endurance       = 5;
    int charisma        = 5;
    int intelligence    = 5;
    int agility         = 5;
    int luck            = 5;
    int specialPoints   = 5;
}

// note: needs to be the same on the client
class PnvServerPlayerData
{
    string name;
    int characterLevel = 1;
    int playerXP;
    ref PnvServerSkillData skills;
    ref PnvServerSpecialData special;

    void PnvServerPlayerData(string name)
    {
        this.name = name;
        skills  = new PnvServerSkillData;
        special = new PnvServerSpecialData;
    }
    

    void AddSkillPoints()
    {
        int baseSkillPoints = 10;
        skills.skillPoints += baseSkillPoints + special.intelligence;
    }

    int GetSneakSkill()
    {
        return Math.Min(skills.Sneak + (2 * special.agility) + Math.Ceil(special.luck / 2.0), 100);
    }

    int GetBarterSkill()
    {
        return Math.Min(skills.Barter + (2 * special.charisma) + Math.Ceil(special.luck / 2.0), 100);
    }

    int GetSpeechSkill()
    {
        return Math.Min(skills.Speech + (2 * special.charisma) + Math.Ceil(special.luck / 2.0), 100);
    }

    int GetEnergyWeaponsSkill()
    {
        return Math.Min(skills.EnergyWeapons + (2 * special.perception) + Math.Ceil(special.luck / 2.0), 100);
    }

    int GetExplosivesSkill()
    {
        return Math.Min(skills.Explosives + (2 * special.perception) + Math.Ceil(special.luck / 2.0), 100);
    }

    int GetGunsSkill()
    {
        return Math.Min(skills.Guns + (2 * special.agility) + Math.Ceil(special.luck / 2.0), 100);
    }

    int GetLockpickingSkill()
    {
        return Math.Min(skills.Lockpicking + (2 * special.perception) + Math.Ceil(special.luck / 2.0), 100);
    }

    int GetMedicineSkill()
    {
        return Math.Min(skills.Medicine + (2 * special.intelligence) + Math.Ceil(special.luck / 2.0), 100);
    }

    int GetMeleeWeaponsSkill()
    {
        return Math.Min(skills.MeleeWeapons + (2 * special.strength) + Math.Ceil(special.luck / 2.0), 100);
    }

    int GetRepairSkill()
    {
        return Math.Min(skills.Repair + (2 * special.intelligence) + Math.Ceil(special.luck / 2.0), 100);
    }

    int GetScienceSkill()
    {
        return Math.Min(skills.Science + (2 * special.intelligence) + Math.Ceil(special.luck / 2.0), 100);
    }

    int GetSurvivalSkill()
    {
        return Math.Min(skills.Survival + (2 * special.endurance) + Math.Ceil(special.luck / 2.0), 100);
    }

    int GetUnarmedSkill()
    {
        return Math.Min(skills.Unarmed + (2 * special.endurance) + Math.Ceil(special.luck / 2.0), 100);
    }
}

class PnvPlayerDataServer {
    private static ref PnvPlayerDataServer m_Instance;
    private ref map<string, ref PnvServerPlayerData> m_PlayerToPlayerData;

    void PnvPlayerDataServer()
    {
        m_PlayerToPlayerData = new map<string, ref PnvServerPlayerData>();
        
        // make sure config folder structure exists
        MakeDirectory(PNV_SERVER_CONFIG_FOLDER);
        MakeDirectory(PNV_SERVER_PLAYER_DATA_FOLDER);
    }

    static ref PnvPlayerDataServer GetInstance()
    {
        if (m_Instance == null)
        {
            m_Instance = new PnvPlayerDataServer();
        }
        return m_Instance;
    }

    // player sent updated skill data from the ui
    void UpdateSkillData(PlayerIdentity playerIdentity, PnvServerSkillData skillData)
    {
        if (!playerIdentity)
        {
            return;
        }

        string playerId = playerIdentity.GetId();
        PnvServerPlayerData playerData = GetPlayerData(playerIdentity);
        if (!playerData)
        {
            PnvServerSkillSystemLogger.Log("Cannot updated skill data.Not data found for player: " + playerId);
            return;
        }
        PnvServerSkillData currentSkillData = playerData.skills;
        PnvServerSpecialData currentSpecialData = playerData.special;

        // validate
        int sum = skillData.EnergyWeapons;
            sum += skillData.Explosives;
            sum += skillData.Guns;
            sum += skillData.Lockpicking;
            sum += skillData.Medicine;
            sum += skillData.MeleeWeapons;
            sum += skillData.Repair;
            sum += skillData.Science;
            sum += skillData.Survival;
            sum += skillData.Unarmed;
            sum += skillData.Sneak;
            sum += skillData.Barter;
            sum += skillData.Speech;
        if (sum > currentSkillData.skillPoints)
        {
            PnvServerSkillSystemLogger.Log("Cannot update skills. Sum changes is larger than remaining skillPoints. Player: " + playerId);
            return;
        }
        if (sum == 0)
        {
            PnvServerSkillSystemLogger.Log("Nothing to be updated. This should not have been sent. Player: " + playerId);
            return;
        }

        currentSkillData.EnergyWeapons += skillData.EnergyWeapons;
        currentSkillData.Explosives += skillData.Explosives;
        currentSkillData.Guns += skillData.Guns;
        currentSkillData.Lockpicking += skillData.Lockpicking;
        currentSkillData.Medicine += skillData.Medicine;
        currentSkillData.MeleeWeapons += skillData.MeleeWeapons;
        currentSkillData.Repair += skillData.Repair;
        currentSkillData.Science += skillData.Science;
        currentSkillData.Survival += skillData.Survival;
        currentSkillData.Unarmed += skillData.Unarmed;
        currentSkillData.Sneak += skillData.Sneak;
        currentSkillData.Barter += skillData.Barter;
        currentSkillData.Speech += skillData.Speech;

        currentSkillData.skillPoints -= sum;


        SavePlayerData(playerId, playerData);
        PnvServerSkillSystemLogger.Log("Updated skills for player: " + playerId);
        SendPlayerData(playerIdentity.GetPlayer());

        //------------------------------------------------------------------//
        PlayerBase cPlayer = PlayerBase.Cast(playerIdentity.GetPlayer());
        if(cPlayer)
        {
            int lockPickSkillValue = Math.Min(currentSkillData.Lockpicking + (2 * currentSpecialData.perception) + Math.Ceil(currentSpecialData.luck / 2.0), 100);
            cPlayer.SetSkillPickLockPatchServer(lockPickSkillValue);
            int explosivesSkillValue = Math.Min(currentSkillData.Explosives + (2 * currentSpecialData.perception) + Math.Ceil(currentSpecialData.luck / 2.0), 100);
            cPlayer.SetSkillExplosivesPatchServer(explosivesSkillValue);
            int repairSkillValue = Math.Min(currentSkillData.Repair + (2 * currentSpecialData.intelligence) + Math.Ceil(currentSpecialData.luck / 2.0), 100);
            cPlayer.SetSkillRepairPatchServer(repairSkillValue);
        }
        //------------------------------------------------------------------//
    }

    // player sent updated special data from the ui
    void UpdateSpecialData(PlayerIdentity playerIdentity, PnvServerSpecialData specialData)
    {
        if (!playerIdentity)
        {
            return;
        }

        string playerId = playerIdentity.GetId();
        PnvServerPlayerData playerData = GetPlayerData(playerIdentity);
        if (!playerData)
        {
            PnvServerSkillSystemLogger.Log("Cannot updated special data. Not data found for player: " + playerId);
            return;
        }
        PnvServerSpecialData currentSpecialData = playerData.special;

        if (currentSpecialData.specialPoints == 0)
        {
            PnvServerSkillSystemLogger.Log("Cannot updated special data. No special points to distribute for player: " + playerId);
            return;
        }

        // validate
        //  initial points and open stat points to distribute
        int statPoints = currentSpecialData.strength;
            statPoints += currentSpecialData.perception;
            statPoints += currentSpecialData.endurance;
            statPoints += currentSpecialData.charisma;
            statPoints += currentSpecialData.intelligence;
            statPoints += currentSpecialData.agility;
            statPoints += currentSpecialData.luck;
            statPoints += currentSpecialData.specialPoints;
        //  selected player stats distribution
        int toBeStatPoints = specialData.strength;
            toBeStatPoints += specialData.perception;
            toBeStatPoints += specialData.endurance;
            toBeStatPoints += specialData.charisma;
            toBeStatPoints += specialData.intelligence;
            toBeStatPoints += specialData.agility;
            toBeStatPoints += specialData.luck;
        if (statPoints != toBeStatPoints)
        {
            PnvServerSkillSystemLogger.Log(string.Format("Stat selection is not valid. Initial points: %1, Selected points: %2, player: %3", statPoints, toBeStatPoints, playerId));
            return;
        }

        currentSpecialData.strength = specialData.strength;
        currentSpecialData.perception = specialData.perception;
        currentSpecialData.endurance = specialData.endurance;
        currentSpecialData.charisma = specialData.charisma;
        currentSpecialData.intelligence = specialData.intelligence;
        currentSpecialData.agility = specialData.agility;
        currentSpecialData.luck = specialData.luck;
        currentSpecialData.specialPoints = 0;

        SavePlayerData(playerId, playerData);
        PnvServerSkillSystemLogger.Log("Updated special stats for player: " + playerId);
        SendPlayerData(playerIdentity.GetPlayer());
    }

    // the server registered an xp event for a player
    void AddXP(PlayerBase player, int baseXP) {
        if (!player)
        {
            return;
        }

        PlayerIdentity identity = player.GetIdentity();
        if (!identity)
        {
            PnvServerSkillSystemLogger.Log("Cannot add XP: no identity.");
            return;
        }

        string playerId = identity.GetId();
        PnvServerPlayerData playerData = GetPlayerData(identity);
        if (!playerData)
        {
            PnvServerSkillSystemLogger.Log("Cannot add XP to player: " + playerId);
            return;
        }

        // respect the configured level cap: if the player is already at or above it,
        // no additional XP should be granted and the function can exit early.
        PnvServerConfigModel cfg = PnvServerConfig.GetConfig();
        if (cfg.maxCharacterLevel > 0 && playerData.characterLevel >= cfg.maxCharacterLevel)
        {
            PnvServerSkillSystemLogger.Log(string.Format("Player %1 is at max level %2; XP ignored.", playerId, playerData.characterLevel));
            return;
        }

        int bonusXP = CalculateBonusXP(playerData.special.intelligence, baseXP);
        playerData.playerXP += (baseXP + bonusXP);
        CheckForLevelUp(playerData);
        SavePlayerData(playerId, playerData);
        PnvServerSkillSystemLogger.Log(string.Format("Added XP %1 and bonus %2 adding up to %3 to player: %4", baseXP, bonusXP, playerData.playerXP, playerId));
        SendPlayerData(player);
    }

    private static int CalculateBonusXP(int intelligence, int baseXP)
    {
        // Bonus is 10% of base XP for every point of intelligence
        int bonusMultiplier = intelligence;
        if (bonusMultiplier > 0)
        {
            return (baseXP * bonusMultiplier) / 10;
        }
        else
        {
            return 0;
        }
    }

    private void CheckForLevelUp(PnvServerPlayerData playerData)
    {
        PnvServerConfigModel cfg = PnvServerConfig.GetConfig();
        int maxLevel = cfg.maxCharacterLevel;
        int requiredXP = CalculateXPForLevel(playerData.characterLevel + 1);
        while (playerData.playerXP >= requiredXP)
        {
            // if a cap is configured and we've reached it, stop leveling
            if (maxLevel > 0 && playerData.characterLevel >= maxLevel)
                break;

            playerData.characterLevel++;
            playerData.AddSkillPoints();
            requiredXP = CalculateXPForLevel(playerData.characterLevel + 1);
        }
    }

    // note: needs to be the same as the formula on the client
    private static int CalculateXPForLevel(int level)
    {
        return (level * (level - 1) / 2) * 1000;
    }

    void ResetPlayerData(PlayerBase player)
    {
        if (!player)
        {
            return;
        }

        // Resolve the identity once. It is frequently null inside EEKilled, and
        // the three separate derefs here were the largest single source of
        // exceptions in the server log.
        PlayerIdentity identity = player.GetIdentity();
        if (!identity)
        {
            PnvServerSkillSystemLogger.Log("Cannot reset player data: no identity on the dying player.");
            return;
        }

        string playerId = identity.GetId();
        PnvServerSkillSystemLogger.Log("Resetting player data of player: " + playerId);
        PnvServerPlayerData playerData = new PnvServerPlayerData(identity.GetName());
        SavePlayerData(playerId, playerData);
        SendPlayerData(player);
    }

    // send the current player data to a player - the player data on the client will be overridden
    void SendPlayerData(PlayerBase player)
    {
        if (!player)
        {
            return;
        }

        PlayerIdentity identity = player.GetIdentity();
        if (!identity)
        {
            PnvServerSkillSystemLogger.Log("Cannot send player data: no identity.");
            return;
        }

        string playerId = identity.GetId();
        PnvServerPlayerData playerData = GetPlayerData(identity);
        if (!playerData)
        {
            PnvServerSkillSystemLogger.Log("Cannot Send player data to player: " + playerId);
            return;
        }

        auto playerDataParams = new Param1<PnvServerPlayerData>(playerData);
        GetGame().RPCSingleParam(player, PNV_SERVER_PLAYER_DATA_TYPE, playerDataParams, true, identity);
        PnvServerSkillSystemLogger.Log("Sent player data to player: " + playerId);
    }

    void SavePlayerDataOnDisconnect(PlayerBase player)
    {
        if (!player) return;
        PlayerIdentity identity = player.GetIdentity();
        if (!identity) return;
        string playerId = identity.GetId();
        if (m_PlayerToPlayerData.Contains(playerId))
        {
            PnvServerPlayerData playerData = m_PlayerToPlayerData.Get(playerId);
            SavePlayerData(playerId, playerData);
        }
    }
    
    PnvServerPlayerData GetPlayerData(PlayerIdentity playerIdentity)
    {
        // Callers pass X.GetIdentity() directly and an identity can legitimately
        // be gone: a disconnecting player, or a body still taking damage after
        // death. Dereferencing it here threw before the caller's own !data check
        // could help, which is where the endurance damage reduction was silently
        // being skipped.
        if (!playerIdentity)
        {
            return null;
        }

        if (!m_PlayerToPlayerData.Contains(playerIdentity.GetId()))
        {
            LoadPlayerData(playerIdentity.GetId());
        }

        if (!m_PlayerToPlayerData.Contains(playerIdentity.GetId()))
        {
            PnvServerPlayerData newPlayerData = new PnvServerPlayerData(playerIdentity.GetName());
            SavePlayerData(playerIdentity.GetId(), newPlayerData);
        }

        return m_PlayerToPlayerData.Get(playerIdentity.GetId());
    }

    private void LoadPlayerData(string playerId)
    {
        string filePath = string.Format("%1%2.json", PNV_SERVER_PLAYER_DATA_FOLDER, playerId);
        PnvServerSkillSystemLogger.Log("Loading Player Data: " + filePath);

        if (!FileExist(filePath))
        {
            PnvServerSkillSystemLogger.Log("File not found for player ID: " + playerId);
            return;
        }

        PnvServerPlayerData playerData;
        string error;
        if (JsonFileLoader<PnvServerPlayerData>.LoadFile(filePath, playerData, error))
        {
            PnvServerSkillSystemLogger.Log("Data loaded for player ID: " + playerId);
            m_PlayerToPlayerData.Set(playerId, playerData);
        }
        else
        {
            PnvServerSkillSystemLogger.Log(string.Format("Error loading data for player ID: %1, error: %2", playerId, error));
        }
    }

    // Fallout skill books: add `points` to one raw skill (config name, e.g. "Guns"), capped at
    // 100. Returns false when nothing changed (unknown skill, already maxed, no data), so the
    // caller keeps the book. Saves, resends and refreshes the patched skill values like
    // UpdateSkillData does.
    bool AddSkillFromBook(PlayerBase player, string skill, int points)
    {
        if (!player || points <= 0)
            return false;
        PlayerIdentity identity = player.GetIdentity();
        if (!identity)
            return false;
        PnvServerPlayerData playerData = GetPlayerData(identity);
        if (!playerData)
            return false;
        PnvServerSkillData s = playerData.skills;

        int current = -1;
        switch (skill)
        {
            case "EnergyWeapons": current = s.EnergyWeapons; break;
            case "Explosives": current = s.Explosives; break;
            case "Guns": current = s.Guns; break;
            case "Lockpicking": current = s.Lockpicking; break;
            case "Medicine": current = s.Medicine; break;
            case "MeleeWeapons": current = s.MeleeWeapons; break;
            case "Repair": current = s.Repair; break;
            case "Science": current = s.Science; break;
            case "Survival": current = s.Survival; break;
            case "Unarmed": current = s.Unarmed; break;
            case "Sneak": current = s.Sneak; break;
            case "Barter": current = s.Barter; break;
            case "Speech": current = s.Speech; break;
        }
        if (current < 0 || current >= 100)
            return false;
        int value = Math.Min(current + points, 100);
        switch (skill)
        {
            case "EnergyWeapons": s.EnergyWeapons = value; break;
            case "Explosives": s.Explosives = value; break;
            case "Guns": s.Guns = value; break;
            case "Lockpicking": s.Lockpicking = value; break;
            case "Medicine": s.Medicine = value; break;
            case "MeleeWeapons": s.MeleeWeapons = value; break;
            case "Repair": s.Repair = value; break;
            case "Science": s.Science = value; break;
            case "Survival": s.Survival = value; break;
            case "Unarmed": s.Unarmed = value; break;
            case "Sneak": s.Sneak = value; break;
            case "Barter": s.Barter = value; break;
            case "Speech": s.Speech = value; break;
        }

        string playerId = identity.GetId();
        SavePlayerData(playerId, playerData);
        PnvServerSkillSystemLogger.Log(string.Format("Skill book: %1 %2 -> %3 for player: %4", skill, current, value, playerId));
        SendPlayerData(player);

        PnvServerSpecialData sp = playerData.special;
        int lockpick = Math.Min(s.Lockpicking + (2 * sp.perception) + Math.Ceil(sp.luck / 2.0), 100);
        int explosives = Math.Min(s.Explosives + (2 * sp.perception) + Math.Ceil(sp.luck / 2.0), 100);
        int repair = Math.Min(s.Repair + (2 * sp.intelligence) + Math.Ceil(sp.luck / 2.0), 100);
        player.SetSkillPickLockPatchServer(lockpick);
        player.SetSkillExplosivesPatchServer(explosives);
        player.SetSkillRepairPatchServer(repair);
        return true;
    }

    private void SavePlayerData(string playerId, PnvServerPlayerData playerData)
    {
        if (playerData)
        {
            m_PlayerToPlayerData.Set(playerId, playerData);
            string filePath = string.Format("%1%2.json", PNV_SERVER_PLAYER_DATA_FOLDER, playerId);
            string error;
            if (JsonFileLoader<PnvServerPlayerData>.SaveFile(filePath, playerData, error))
            {
                PnvServerSkillSystemLogger.Log("Persisted data for player ID: " + playerId);
            }
            else
            {
                PnvServerSkillSystemLogger.Log(string.Format("Error saving data for player ID: %1, error: %2", playerId, error));
            }
        }
    }
};

//============================================================
// Is this entity a genuine, client-controlled player character?
//
// The admin menu (VPPAdminTools) spawns vanilla SurvivorM_* bots, and those ARE
// PlayerBase, so every `modded class PlayerBase` hook in this mod fires for them
// too. That is how killing an admin-spawned "survivor_mierk" wiped the KILLER:
// the bot's EEKilled ran our death-reset, and the bot reports an identity that
// does not belong to it, so the reset landed on a live player's save data.
//
// The first version of this test compared identity.GetPlayer() with the dying
// entity. That failed on live servers for REAL players (2026-09-09: no XP for a
// player kill, and by the same gate no death reset and no quest wipe), so the
// identity is not a reliable witness at death time.
//
// The test now uses something only a real client ever does: pass through
// MissionServer.InvokeOnConnect, which the engine drives from the client's
// ClientNew / ClientReady events and which calls PlayerBase.OnConnect() on the
// character it just handed to that client. Respawns and reconnects raise
// ClientReady again for the new body, so every client character is marked.
// A bot is created by script and never gets a ClientReady event, so it is
// never marked, whatever identity it happens to report.
//============================================================
modded class PlayerBase
{
    //! Server-side only. True once this body was handed to a connected client.
    protected bool m_PNV_ClientCharacter;

    override void OnConnect()
    {
        super.OnConnect();
        m_PNV_ClientCharacter = true;
    }

    bool PNV_IsClientCharacter()
    {
        return m_PNV_ClientCharacter;
    }
}

class PnvServerPlayerCheck
{
    static bool IsRealPlayer(PlayerBase player)
    {
        if (!player)
        {
            return false;
        }

        return player.PNV_IsClientCharacter();
    }
}
