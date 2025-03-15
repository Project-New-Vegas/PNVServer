// kill infected
modded class ZombieBase
{
    private EntityAI m_lastDamageDealer;

    override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
    {
        m_lastDamageDealer = source;
        return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
    }

    override void EEKilled(Object killer)
    {
        super.EEKilled(killer);

        // use m_lastDamageDealer as killer is not reliable
        // I assume in some cases extra damage is applied (like shock, blood) that actually kills the entity and registers as a suicide.
        PnvServerAddXpHelper.AddXp(m_lastDamageDealer, PnvServerConfig.GetConfig().xpKillInfected);
    }
}

// kill animal
modded class AnimalBase
{
    private EntityAI m_lastDamageDealer;

    override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
    {
        m_lastDamageDealer = source;
        return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
    }

    override void EEKilled(Object killer)
    {
        super.EEKilled(killer);
        
        // use m_lastDamageDealer as killer is not reliable
        // I assume in some cases extra damage is applied (like shock, blood) that actually kills the entity and registers as a suicide.
        // ToDo PP make this more granular - S (fox, hare), M (deer, cow), L (wolf), XL (bear)
        PnvServerAddXpHelper.AddXp(m_lastDamageDealer, PnvServerConfig.GetConfig().xpKillAnimal);
    }
}

// kill player
modded class PlayerBase
{
    private EntityAI m_lastDamageDealer;

    override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
    {
        m_lastDamageDealer = source;
        return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
    }

    override void EEKilled(Object killer)
    {
        super.EEKilled(killer);
        
        // use m_lastDamageDealer as killer is not reliable
        // I assume in some cases extra damage is applied (like shock, blood) that actually kills the entity and registers as a suicide.
        PnvServerAddXpHelper.AddXp(m_lastDamageDealer, PnvServerConfig.GetConfig().xpKillPlayer);
    }
}

// shoot weapon - useful for testing
modded class Weapon_Base
{
    override void EEFired(int muzzleType, int mode, string ammoType)
    {
        super.EEFired(muzzleType, mode, ammoType);
        PnvServerAddXpHelper.AddXp(this, PnvServerConfig.GetConfig().xpFireGun);
    }
}

class PnvServerAddXpHelper
{
    static void AddXp(EntityAI target, int amount)
    {
        if (GetGame().IsServer() && target && amount > 0)
        {
            Man player = target.GetHierarchyRootPlayer(); 
            if (player)
            {
                PnvPlayerDataServer.GetInstance().AddXP(player, amount);
            }
        }
    }
}