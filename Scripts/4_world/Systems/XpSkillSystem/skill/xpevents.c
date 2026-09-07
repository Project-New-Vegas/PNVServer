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
        PnvServerAddXpHelper.AddXp(m_lastDamageDealer, PnvServerConfig.GetConfig().xpKillInfected, this);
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
        PnvServerAddXpHelper.AddXp(m_lastDamageDealer, PnvServerConfig.GetConfig().xpKillAnimal, this);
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

        // Only a genuine, client-controlled character pays the player-kill bounty.
        // The admin menu spawns vanilla SurvivorM_* bots, which ARE PlayerBase, so
        // each one killed was paying the full xpKillPlayer of 500. That is why two
        // bot kills were enough to reach level 2. Bots now pay xpKillBot instead.
        if (!PnvServerPlayerCheck.IsRealPlayer(this))
        {
            PnvServerAddXpHelper.AddXp(m_lastDamageDealer, PnvServerConfig.GetConfig().xpKillBot, this);
            return;
        }

        // use m_lastDamageDealer as killer is not reliable
        // I assume in some cases extra damage is applied (like shock, blood) that actually kills the entity and registers as a suicide.
        PnvServerAddXpHelper.AddXp(m_lastDamageDealer, PnvServerConfig.GetConfig().xpKillPlayer, this);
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
    /*
        `victim` is the entity whose death triggered the award. It exists to stop
        a player being paid the kill bounty for their OWN death.

        m_lastDamageDealer is whatever last damaged the entity. For a death with
        no external attacker -- self-inflicted, fall damage, or damage applied
        through AddHealth, which registers as a suicide with the entity as its
        own killer -- that resolves back to the dying player. They were then
        credited xpKillPlayer (500) for dying. At Intelligence 10 the bonus is
        another 500, which is exactly the 1000 needed for level 2, so the client
        was sent a level-up and then, later in the same EEKilled chain, the
        resetOnDeath hook wiped the character back to level 1 with default
        SPECIAL. Players reported it as "hit level 2 and lost everything".
        Confirmed in a live log: 12 kill awards and 12 resets, same account,
        paired one to one, with no second player ever receiving XP.

        Left as an optional parameter so the Weapon_Base fire hook can keep
        calling this with two arguments.

        This deliberately does NOT refuse a recipient who is dead. A mutual kill
        should still pay the killer, and the audit found no case where XP was
        reaching a corpse.
    */
    static void AddXp(EntityAI target, int amount, EntityAI victim = null)
    {
        if (!GetGame().IsServer() || !target || amount <= 0)
        {
            return;
        }

        Man player = target.GetHierarchyRootPlayer();
        if (!player)
        {
            return;
        }

        // no bounty for your own death
        EntityAI recipient = EntityAI.Cast(player);
        if (victim && recipient && recipient == victim)
        {
            PnvServerSkillSystemLogger.Log("Ignoring self-attributed kill XP.");
            return;
        }

        if (!player.GetIdentity())
        {
            return;
        }

        PnvPlayerDataServer.GetInstance().AddXP(player, amount);
    }
}