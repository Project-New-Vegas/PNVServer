modded class PNV_Animals_Gecko_Young_Irradiated
{
    RadTrigger m_AliveTrigger;

    override void EEInit()
    {
        super.EEInit();

        if (GetGame().IsServer())
        {
            // Create a trigger for the alive zombie
            m_AliveTrigger = RadTrigger.Cast(GetGame().CreateObject("RadTrigger", GetPosition(), false));
            if (m_AliveTrigger)
            {
                // Configure the alive trigger
                m_AliveTrigger.SetRadiationQty(3); // strong radiation while alive
                m_AliveTrigger.SetRadius(1);        // adjust radius as needed
                m_AliveTrigger.SetCenter(GetPosition());
                m_AliveTrigger.SetEntryCloud(false); // creature field: screen effect only, no bomb cloud

                // Keep trigger synced with zombie position
                GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(UpdateAliveTrigger, 1000, true);
            }
        }
    }

    void UpdateAliveTrigger()
    {
        if (!this || !IsAlive())
        {
            GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(UpdateAliveTrigger);
            return;
        }

        if (m_AliveTrigger)
            m_AliveTrigger.SetPosition(GetPosition());
    }

    override void EEKilled(Object killer)
    {
        super.EEKilled(killer);

        // Delete alive trigger
        if (m_AliveTrigger)
        {
            GetGame().ObjectDelete(m_AliveTrigger);
            m_AliveTrigger = null;
        }

        // Spawn weaker corpse trigger
        RadTrigger corpseTrigger = RadTrigger.Cast(GetGame().CreateObject("RadTrigger", GetPosition(), false));
        if (corpseTrigger)
        {
            corpseTrigger.SetRadiationQty(1); // weaker when dead
            corpseTrigger.SetRadius(0.3);
            corpseTrigger.SetCenter(GetPosition());
            corpseTrigger.SetEntryCloud(false); // creature field: screen effect only, no bomb cloud
        }
    }

    override void EEDelete(EntityAI parent)
    {
        super.EEDelete(parent);

        // Cleanup if zombie despawns before dying
        if (m_AliveTrigger)
        {
            GetGame().ObjectDelete(m_AliveTrigger);
            GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(UpdateAliveTrigger);
        }
    }
}

modded class PNV_Animals_Gecko_Adult_Irradiated
{
    RadTrigger m_AliveTrigger;

    override void EEInit()
    {
        super.EEInit();

        if (GetGame().IsServer())
        {
            // Create a trigger for the alive zombie
            m_AliveTrigger = RadTrigger.Cast(GetGame().CreateObject("RadTrigger", GetPosition(), false));
            if (m_AliveTrigger)
            {
                // Configure the alive trigger
                m_AliveTrigger.SetRadiationQty(3); // strong radiation while alive
                m_AliveTrigger.SetRadius(1);        // adjust radius as needed
                m_AliveTrigger.SetCenter(GetPosition());
                m_AliveTrigger.SetEntryCloud(false); // creature field: screen effect only, no bomb cloud

                // Keep trigger synced with zombie position
                GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(UpdateAliveTrigger, 1000, true);
            }
        }
    }

    void UpdateAliveTrigger()
    {
        if (!this || !IsAlive())
        {
            GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(UpdateAliveTrigger);
            return;
        }

        if (m_AliveTrigger)
            m_AliveTrigger.SetPosition(GetPosition());
    }

    override void EEKilled(Object killer)
    {
        super.EEKilled(killer);

        // Delete alive trigger
        if (m_AliveTrigger)
        {
            GetGame().ObjectDelete(m_AliveTrigger);
            m_AliveTrigger = null;
        }

        // Spawn weaker corpse trigger
        RadTrigger corpseTrigger = RadTrigger.Cast(GetGame().CreateObject("RadTrigger", GetPosition(), false));
        if (corpseTrigger)
        {
            corpseTrigger.SetRadiationQty(1); // weaker when dead
            corpseTrigger.SetRadius(0.3);
            corpseTrigger.SetCenter(GetPosition());
            corpseTrigger.SetEntryCloud(false); // creature field: screen effect only, no bomb cloud
        }
    }

    override void EEDelete(EntityAI parent)
    {
        super.EEDelete(parent);

        // Cleanup if zombie despawns before dying
        if (m_AliveTrigger)
        {
            GetGame().ObjectDelete(m_AliveTrigger);
            GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(UpdateAliveTrigger);
        }
    }
}