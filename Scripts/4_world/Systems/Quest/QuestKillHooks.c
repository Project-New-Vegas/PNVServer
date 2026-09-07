// Server-side hooks that feed the quest engine:
//  - creature deaths advance KILL objectives (tracks the damage dealer the same
//    way the XP system does, since `killer` is unreliable),
//  - player death wipes that player's quests + history (fresh-character rule).
//
// These are separate modded layers from the XP system's hooks; modded classes
// stack, and each layer keeps its own damage-dealer field.

modded class ZombieBase
{
    private EntityAI m_QuestLastDealer;

    override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
    {
        m_QuestLastDealer = source;
        return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
    }

    override void EEKilled(Object killer)
    {
        super.EEKilled(killer);
        QuestKillHelper.ReportKill(m_QuestLastDealer, GetType());
    }
}

modded class AnimalBase
{
    private EntityAI m_QuestLastDealer;

    override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
    {
        m_QuestLastDealer = source;
        return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
    }

    override void EEKilled(Object killer)
    {
        super.EEKilled(killer);
        QuestKillHelper.ReportKill(m_QuestLastDealer, GetType());
    }
}

modded class PlayerBase
{
    override void EEKilled(Object killer)
    {
        super.EEKilled(killer);
        if (!GetGame().IsServer())
            return;

        // Same trap as the XP death reset. Admin-spawned SurvivorM_* bots are
        // PlayerBase, so this hook fires on their death too, and an `if (id)`
        // check is not enough: a bot can report an identity that belongs to
        // somebody else, which wiped that live player's quest progress.
        if (!PnvServerPlayerCheck.IsRealPlayer(this))
            return;

        PlayerIdentity id = GetIdentity();
        if (id)
            QuestServer.WipePlayer(id, id.GetId());
    }
}

class QuestKillHelper
{
    static void ReportKill(EntityAI dealer, string killedType)
    {
        if (!GetGame().IsServer() || !dealer)
            return;
        Man man = dealer.GetHierarchyRootPlayer();
        if (!man)
            return;
        PlayerBase player = PlayerBase.Cast(man);
        if (!player)
            return;
        PlayerIdentity identity = player.GetIdentity();
        if (!identity)
            return;
        QuestServer.OnCreatureKilled(player, identity, identity.GetId(), killedType);
    }
}
