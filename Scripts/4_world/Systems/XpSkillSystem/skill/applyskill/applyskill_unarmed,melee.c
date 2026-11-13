// server side skill checks

modded class ZombieBase
{
    // unarmed skill - apply extra damage when hitting an infected unarmed
    // melee skill - apply extra damage when hitting an infected with something
    override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
    {
        PnvServerExtraDamageHelper.ApplyExtraDamage(damageResult, damageType, source, dmgZone, this);
        // add the real damage
        return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
    }
}

modded class AnimalBase
{
    // unarmed skill - apply extra damage when hitting an animal unarmed
    // melee skill - apply extra damage when hitting an animal with something
    override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
    {
        PnvServerExtraDamageHelper.ApplyExtraDamage(damageResult, damageType, source, dmgZone, this);
        // add the real damage
        return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
    }
}

modded class PlayerBase
{
    // unarmed skill - apply extra damage when hitting an animal unarmed
    // melee skill - apply extra damage when hitting an animal with something
    override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
    {
        PnvServerExtraDamageHelper.ApplyExtraDamage(damageResult, damageType, source, dmgZone, this);
        // add the real damage
        return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
    }
}

class PnvServerExtraDamageHelper
{
    static void ApplyExtraDamage(TotalDamageResult damageResult, int damageType, EntityAI source, string dmgZone, EntityAI target)
    {
        ApplyPerkDamage(damageResult, damageType, source, dmgZone, target);
        if (damageType != DamageType.CLOSE_COMBAT)
        {
            return;
        }

        Man player;
        PnvServerPlayerData playerData;
        // source of damage is CLOSE_COMBAT and the player directly -> unarmed
        if (source.IsPlayer() && Class.CastTo(player, source))
        {
            playerData = PnvPlayerDataServer.GetInstance().GetPlayerData(player.GetIdentity());
            if (playerData)
            {
                AddExtraDamage(damageResult, dmgZone, playerData.GetUnarmedSkill(), PnvServerConfig.GetConfig().maxExtraDamageMultiplierUnarmed, target, player.GetIdentity().GetId());
            }
        }
        else
        {
            // source of damage is CLOSE_COMBAT and not the player directly -> melee
            player = source.GetHierarchyRootPlayer();
            if (player)
            {
                playerData = PnvPlayerDataServer.GetInstance().GetPlayerData(player.GetIdentity());
                if (playerData)
                {
                    AddExtraDamage(damageResult, dmgZone, playerData.GetMeleeWeaponsSkill(), PnvServerConfig.GetConfig().maxExtraDamageMultiplierMelee, target, player.GetIdentity().GetId());
                }
            }
        }
    }

    // Bloody Mess, Iron Fist, Hunter, Entomologist, Robotics Expert and the four opposite/same-sex perks
    static void ApplyPerkDamage(TotalDamageResult damageResult, int damageType, EntityAI source, string dmgZone, EntityAI target)
    {
        if (!source || !target || !damageResult)
            return;

        Man attacker;
        bool unarmed = damageType == DamageType.CLOSE_COMBAT && source.IsPlayer();
        if (source.IsPlayer())
            Class.CastTo(attacker, source);
        else
            attacker = source.GetHierarchyRootPlayer();
        if (!attacker || attacker == target)
            return;

        PnvServerPlayerData data = PnvPlayerDataServer.GetInstance().GetPlayerData(attacker.GetIdentity());
        if (!data)
            return;
        PnvPerkData perks = data.perks;

        float percent = 0;
        if (perks.Has("BloodyMess"))
            percent += 5;
        if (unarmed)
            percent += 10 * perks.Rank("IronFist");

        PlayerBase human = PlayerBase.Cast(target);
        if (human)
        {
            if (human.IsMale() && (perks.Has("BlackWidow") || perks.Has("ConfirmedBachelor")))
                percent += 10;
            if (!human.IsMale() && (perks.Has("LadyKiller") || perks.Has("CherchezLaFemme")))
                percent += 10;
        }
        else if (IsRobot(target))
        {
            if (perks.Has("RoboticsExpert"))
                percent += 25;
        }
        else if (IsInsect(target))
        {
            if (perks.Has("Entomologist"))
                percent += 50;
        }
        else if (IsAnimal(target))
        {
            if (perks.Has("Hunter"))
                percent += 25;
        }

        if (percent > 0)
            AddExtraDamage(damageResult, dmgZone, 100, percent / 100.0, target, attacker.GetIdentity().GetId());
    }

    static bool IsRobot(EntityAI target)
    {
        string type = target.GetType();
        return type.Contains("Securitron") || type.Contains("Protectron") || type.Contains("MrHandy") || type.Contains("Eyebot") || type.Contains("PNV_Animals_ED_");
    }

    static bool IsInsect(EntityAI target)
    {
        string type = target.GetType();
        return type.Contains("Radroach") || type.Contains("Cazador") || type.Contains("Mantis") || type.Contains("RadScorpion");
    }

    static bool IsAnimal(EntityAI target)
    {
        if (target.IsInherited(AnimalBase))
            return true;
        string type = target.GetType();
        return type.Contains("BigHorner") || type.Contains("Brahmin") || type.Contains("DeathClaw") || type.Contains("Gecko") || type.Contains("MoleRat") || type.Contains("YaoGuai") || type.Contains("Mirelurk");
    }

    private static void AddExtraDamage(TotalDamageResult damageResult, string dmgZone, int skill, float maxExtraDamageMultiplier, EntityAI target, string playerId)
    {
        float extraDamage = (skill / 100.0) * maxExtraDamageMultiplier * damageResult.GetDamage(dmgZone, "Health");
        if (extraDamage > 0)
        {
            // add bonus to global/main (no zone/type) health
            target.AddHealth("", "", -extraDamage);
            PnvServerSkillSystemLogger.Log(string.Format("Added %1 extra damage to %2 for player: %3", extraDamage, target, playerId));
            // re-add a tiny bit of health - if the entity is killed by the extra damage, then the kill event is fired
            // as a suicide (the entity is the killer) and the player will get no xp
            target.AddHealth("", "", 0.1);
        }
    }
}