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

modded class RadTrigger
{
    override float GetResistencePercent(PlayerIdentity playerIdentity)
    {
        PnvServerPlayerData playerData = PnvPlayerDataServer.GetInstance().GetPlayerData(playerIdentity); 
        int resistencePercent = (playerData.special.endurance - 1 )* 4;
        return resistencePercent;
    }
}