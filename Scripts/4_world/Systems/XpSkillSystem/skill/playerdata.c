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

    int ByName(string skill)
    {
        switch (skill)
        {
            case "EnergyWeapons": return EnergyWeapons;
            case "Explosives": return Explosives;
            case "Guns": return Guns;
            case "Lockpicking": return Lockpicking;
            case "Medicine": return Medicine;
            case "MeleeWeapons": return MeleeWeapons;
            case "Repair": return Repair;
            case "Science": return Science;
            case "Survival": return Survival;
            case "Unarmed": return Unarmed;
            case "Sneak": return Sneak;
            case "Barter": return Barter;
            case "Speech": return Speech;
        }
        return 0;
    }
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

    static bool InRange(int value)
    {
        return value >= 1 && value <= 10;
    }

    bool AllInRange()
    {
        return InRange(strength) && InRange(perception) && InRange(endurance) && InRange(charisma) && InRange(intelligence) && InRange(agility) && InRange(luck);
    }

    // a hand-edited or old save: pull every stat back into 1..10; true when something changed
    bool ClampStats()
    {
        bool changed = !AllInRange() || specialPoints < 0;
        strength = Math.Clamp(strength, 1, 10);
        perception = Math.Clamp(perception, 1, 10);
        endurance = Math.Clamp(endurance, 1, 10);
        charisma = Math.Clamp(charisma, 1, 10);
        intelligence = Math.Clamp(intelligence, 1, 10);
        agility = Math.Clamp(agility, 1, 10);
        luck = Math.Clamp(luck, 1, 10);
        specialPoints = Math.Max(specialPoints, 0);
        return changed;
    }
}

// note: needs to be the same on the client
class PnvServerPlayerData
{
    string name;
    int characterLevel = 1;
    int playerXP;
    ref PnvServerSkillData skills;
    ref PnvServerSpecialData special;
    ref PnvPerkData perks;

    void PnvServerPlayerData(string name)
    {
        this.name = name;
        skills  = new PnvServerSkillData;
        special = new PnvServerSpecialData;
        perks   = new PnvPerkData;
    }
    

    void AddSkillPoints()
    {
        int baseSkillPoints = 10;
        skills.skillPoints += baseSkillPoints + Math.Min(special.intelligence + perks.trained[PnvPerks.INT], 10) + 2 * perks.Rank("Educated");
    }

    int GetBaseSpecial(int stat)
    {
        switch (stat)
        {
            case PnvPerks.STR: return special.strength;
            case PnvPerks.PER: return special.perception;
            case PnvPerks.END: return special.endurance;
            case PnvPerks.CHA: return special.charisma;
            case PnvPerks.INT: return special.intelligence;
            case PnvPerks.AGI: return special.agility;
            case PnvPerks.LCK: return special.luck;
        }
        return 0;
    }

    // SPECIAL with perk bonuses (Intense Training, Solar Powered, Night Person), capped at 10
    int Sp(int stat)
    {
        return PnvPerks.Effective(GetBaseSpecial(stat), perks, stat);
    }

    protected int Derived(int raw, int governing, string skill)
    {
        return Math.Min(raw + (2 * Sp(governing)) + Math.Ceil(Sp(PnvPerks.LCK) / 2.0) + PnvPerks.SkillBonus(perks, skill), 100);
    }

    int GetSkill(string skillName)
    {
        switch (skillName)
        {
            case "Sneak": return GetSneakSkill();
            case "Barter": return GetBarterSkill();
            case "Speech": return GetSpeechSkill();
            case "Guns": return GetGunsSkill();
            case "EnergyWeapons": return GetEnergyWeaponsSkill();
            case "Explosives": return GetExplosivesSkill();
            case "Lockpicking": return GetLockpickingSkill();
            case "Medicine": return GetMedicineSkill();
            case "MeleeWeapons": return GetMeleeWeaponsSkill();
            case "Repair": return GetRepairSkill();
            case "Science": return GetScienceSkill();
            case "Survival": return GetSurvivalSkill();
            case "Unarmed": return GetUnarmedSkill();
        }
        return 0;
    }

    PnvPerkSubject PerkSubject(bool male)
    {
        PnvPerkSubject who = new PnvPerkSubject();
        who.level = characterLevel;
        who.male = male;
        for (int s = 0; s < PnvPerks.SPECIAL_COUNT; s++)
        {
            who.special.Insert(Sp(s));
            who.trainable.Insert(GetBaseSpecial(s) + perks.trained[s]);
        }
        array<string> names = {"Barter", "EnergyWeapons", "Explosives", "Guns", "Lockpicking", "Medicine", "MeleeWeapons", "Repair", "Science", "Sneak", "Speech", "Survival", "Unarmed"};
        foreach (string n : names)
            who.skills.Set(n, GetSkill(n));
        return who;
    }

    int GetSneakSkill()
    {
        return Derived(skills.Sneak, PnvPerks.AGI, "Sneak");
    }

    int GetBarterSkill()
    {
        return Derived(skills.Barter, PnvPerks.CHA, "Barter");
    }

    int GetSpeechSkill()
    {
        return Derived(skills.Speech, PnvPerks.CHA, "Speech");
    }

    int GetEnergyWeaponsSkill()
    {
        return Derived(skills.EnergyWeapons, PnvPerks.PER, "EnergyWeapons");
    }

    int GetExplosivesSkill()
    {
        return Derived(skills.Explosives, PnvPerks.PER, "Explosives");
    }

    int GetGunsSkill()
    {
        return Derived(skills.Guns, PnvPerks.AGI, "Guns");
    }

    int GetLockpickingSkill()
    {
        return Derived(skills.Lockpicking, PnvPerks.PER, "Lockpicking");
    }

    int GetMedicineSkill()
    {
        return Derived(skills.Medicine, PnvPerks.INT, "Medicine");
    }

    int GetMeleeWeaponsSkill()
    {
        return Derived(skills.MeleeWeapons, PnvPerks.STR, "MeleeWeapons");
    }

    int GetRepairSkill()
    {
        return Derived(skills.Repair, PnvPerks.INT, "Repair");
    }

    int GetScienceSkill()
    {
        return Derived(skills.Science, PnvPerks.INT, "Science");
    }

    int GetSurvivalSkill()
    {
        return Derived(skills.Survival, PnvPerks.END, "Survival");
    }

    int GetUnarmedSkill()
    {
        return Derived(skills.Unarmed, PnvPerks.END, "Unarmed");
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
        // every change must be a raise, and no skill may go past 100 in game (the skill screen's own limits)
        array<string> names = {"Barter", "EnergyWeapons", "Explosives", "Guns", "Lockpicking", "Medicine", "MeleeWeapons", "Repair", "Science", "Sneak", "Speech", "Survival", "Unarmed"};
        foreach (string skillName : names)
        {
            int delta = skillData.ByName(skillName);
            if (delta < 0 || (delta > 0 && playerData.GetSkill(skillName) + delta > 100))
            {
                PnvServerSkillSystemLogger.Log(string.Format("Cannot update skills. %1 change %2 is negative or goes past 100. Player: %3", skillName, delta, playerId));
                return;
            }
        }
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

        RefreshPatchedSkills(PlayerBase.Cast(playerIdentity.GetPlayer()), playerData);
    }

    // the synced lockpick / explosives / repair values the shared code reads
    void RefreshPatchedSkills(PlayerBase player, PnvServerPlayerData playerData)
    {
        if (!player || !playerData)
            return;
        player.SetSkillPickLockPatchServer(playerData.GetLockpickingSkill());
        player.SetSkillExplosivesPatchServer(playerData.GetExplosivesSkill());
        player.SetSkillRepairPatchServer(playerData.GetRepairSkill());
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
        if (!specialData.AllInRange())
        {
            PnvServerSkillSystemLogger.Log("Stat selection is not valid. A stat is outside 1..10, player: " + playerId);
            return;
        }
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

        int bonusXP = CalculateBonusXP(playerData.Sp(PnvPerks.INT), baseXP);
        bonusXP += (baseXP * playerData.perks.Rank("SwiftLearner")) / 10;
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
            if (playerData.characterLevel % PnvPerks.PERK_EVERY_LEVELS == 0)
                playerData.perks.points++;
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
            if (!playerData.perks)
            {
                // saved before perks existed: hand out the points the character's level already earned
                playerData.perks = new PnvPerkData;
                playerData.perks.points = playerData.characterLevel / PnvPerks.PERK_EVERY_LEVELS;
            }
            playerData.perks.EnsureValid();
            if (!playerData.special)
                playerData.special = new PnvServerSpecialData;
            if (playerData.special.ClampStats())
                PnvServerSkillSystemLogger.Log("S.P.E.C.I.A.L. outside 1..10 in the save, clamped for player ID: " + playerId);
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

        RefreshPatchedSkills(player, playerData);
        return true;
    }

    // player picked a perk on the perk screen; `choice` is the SPECIAL index for Intense Training
    void PickPerk(PlayerIdentity identity, string perkId, int choice)
    {
        if (!identity)
            return;
        PlayerBase player = PlayerBase.Cast(identity.GetPlayer());
        PnvServerPlayerData playerData = GetPlayerData(identity);
        PnvPerkDef def = PnvPerks.Get(perkId);
        if (!player || !playerData || !def)
            return;

        string playerId = identity.GetId();
        if (playerData.perks.points <= 0)
        {
            PnvServerSkillSystemLogger.Log("Perk pick refused, no perk points. Player: " + playerId);
            return;
        }
        PnvPerkSubject who = playerData.PerkSubject(player.IsMale());
        string blocker = PnvPerks.Blocker(def, playerData.perks, who);
        if (blocker != "")
        {
            PnvServerSkillSystemLogger.Log(string.Format("Perk pick refused (%1: %2). Player: %3", perkId, blocker, playerId));
            return;
        }
        if (def.choosesSpecial)
        {
            if (choice < 0 || choice >= PnvPerks.SPECIAL_COUNT || who.trainable[choice] >= 10)
            {
                PnvServerSkillSystemLogger.Log(string.Format("Perk pick refused (%1: bad stat %2). Player: %3", perkId, choice, playerId));
                return;
            }
            playerData.perks.trained[choice] = playerData.perks.trained[choice] + 1;
        }

        playerData.perks.points--;
        playerData.perks.AddRank(perkId);
        if (perkId == "HereAndNow")
        {
            playerData.playerXP = Math.Max(playerData.playerXP, CalculateXPForLevel(playerData.characterLevel + 1));
            CheckForLevelUp(playerData);
        }

        SavePlayerData(playerId, playerData);
        PnvServerSkillSystemLogger.Log(string.Format("Perk %1 rank %2 for player: %3", perkId, playerData.perks.Rank(perkId), playerId));
        SendPlayerData(player);
        RefreshPatchedSkills(player, playerData);
    }

    // perks that are never picked (Power Armor Training): dialogue and item grants; false if already owned
    bool GrantPerk(PlayerBase player, string perkId)
    {
        if (!player)
            return false;
        PlayerIdentity identity = player.GetIdentity();
        PnvServerPlayerData playerData = GetPlayerData(identity);
        PnvPerkDef def = PnvPerks.Get(perkId);
        if (!playerData || !def || playerData.perks.Rank(perkId) >= def.maxRank)
            return false;

        playerData.perks.AddRank(perkId);
        SavePlayerData(identity.GetId(), playerData);
        PnvServerSkillSystemLogger.Log(string.Format("Granted perk %1 to player: %2", perkId, identity.GetId()));
        SendPlayerData(player);
        RefreshPatchedSkills(player, playerData);
        return true;
    }

    // a dialogue choice with a GRANT_PERK consequence was taken: re-check it against the server's own copy
    // of that NPC's dialogue (NPC in reach, choice exists, skill and quest gates hold) before granting
    void GrantPerkFromDialogue(PlayerIdentity identity, string dialogueId, int nodeId, int choiceIdx)
    {
        if (!identity || dialogueId == "")
            return;
        PlayerBase player = PlayerBase.Cast(identity.GetPlayer());
        if (!player || !player.IsAlive())
            return;
        string playerId = identity.GetId();

        if (!IsNearDialogueSource(player, dialogueId))
        {
            PnvServerSkillSystemLogger.Log(string.Format("Dialogue perk refused: no '%1' NPC in reach. Player: %2", dialogueId, playerId));
            return;
        }

        array<ref DialogueNode> tree;
        string npcName;
        if (!DialogueJsonLoader.LoadTreeFromJson(dialogueId, tree, npcName) && !DialogueJsonLoader.LoadTreeFromConfig(dialogueId, tree, npcName))
            return;
        DialogueChoice choice = FindChoice(tree, nodeId, choiceIdx);
        if (!choice)
            return;

        string perkId = "";
        for (int i = 0; i < choice.consequences.Count(); i++)
        {
            DialogueConsequence c = choice.consequences[i];
            if (c && c.type == DIALOGUE_CONSEQ_GRANT_PERK)
                perkId = c.target;
        }
        if (perkId == "")
            return;

        PnvServerPlayerData playerData = GetPlayerData(identity);
        if (!playerData)
            return;
        if (choice.requiredSkill != "" && choice.requiredSkillValue > 0 && playerData.GetSkill(choice.requiredSkill) < choice.requiredSkillValue)
        {
            PnvServerSkillSystemLogger.Log(string.Format("Dialogue perk refused: %1 below %2. Player: %3", choice.requiredSkill, choice.requiredSkillValue, playerId));
            return;
        }
        if (!QuestConditionHolds(playerId, choice))
        {
            PnvServerSkillSystemLogger.Log(string.Format("Dialogue perk refused: quest condition on '%1' not met. Player: %2", choice.conditionTarget, playerId));
            return;
        }

        GrantPerk(player, perkId);
    }

    protected bool IsNearDialogueSource(PlayerBase player, string dialogueId)
    {
        array<Object> objects = new array<Object>;
        GetGame().GetObjectsAtPosition(player.GetPosition(), 6, objects, null);
        foreach (Object obj : objects)
        {
            if (obj != player && DialogueManager.GetSourceDialogueId(obj) == dialogueId)
                return true;
        }
        return false;
    }

    protected DialogueChoice FindChoice(array<ref DialogueNode> tree, int nodeId, int choiceIdx)
    {
        if (!tree)
            return null;
        for (int n = 0; n < tree.Count(); n++)
        {
            DialogueNode node = tree[n];
            if (node && node.id == nodeId && choiceIdx >= 0 && choiceIdx < node.choices.Count())
                return node.choices[choiceIdx];
        }
        return null;
    }

    protected bool QuestConditionHolds(string uid, DialogueChoice choice)
    {
        if (choice.conditionType == DLG_QCOND_NONE || choice.conditionTarget == "")
            return true;
        QuestDefJson def = QuestServer.GetDef(choice.conditionTarget);
        QuestPlayerStateJson st = QuestServer.GetPlayerState(uid, false);
        QuestProgressJson prog = null;
        if (st)
            prog = QuestServer.GetProgress(st, choice.conditionTarget, false);

        if (choice.conditionType == DLG_QCOND_OFFERABLE)
        {
            if (prog || !def)
                return false;
            return QuestServer.ArePrereqsMet(uid, def);
        }
        if (choice.conditionType == DLG_QCOND_ACTIVE)
        {
            if (!prog)
                return false;
            return prog.completed == 0;
        }
        if (choice.conditionType == DLG_QCOND_READY_TURNIN)
        {
            if (!prog || !def || prog.completed != 0)
                return false;
            QuestObjectiveJson o = QuestServer.ObjectiveById(def, choice.conditionValue);
            if (!o)
                return false;
            return QuestServer.IsObjectiveCurrent(def, prog, o);
        }
        return true;
    }

    bool HasPerk(PlayerBase player, string perkId)
    {
        if (!player)
            return false;
        PnvServerPlayerData playerData = GetPlayerData(player.GetIdentity());
        if (!playerData)
            return false;
        return playerData.perks.Has(perkId);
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

modded class PNV_PerkAccess
{
    override int Rank(PlayerBase player, string perkId)
    {
        if (!player)
            return 0;
        PnvServerPlayerData data = PnvPlayerDataServer.GetInstance().GetPlayerData(player.GetIdentity());
        if (!data || !data.perks)
            return 0;
        return data.perks.Rank(perkId);
    }

    // server owners can drop the Power Armor Training requirement (powerArmorTrainingRequired in XpSkillSystem_V001.json)
    override bool CanWearPowerArmor(PlayerBase player)
    {
        if (!PnvServerConfig.GetConfig().powerArmorTrainingRequired)
            return true;
        return super.CanWearPowerArmor(player);
    }
};
