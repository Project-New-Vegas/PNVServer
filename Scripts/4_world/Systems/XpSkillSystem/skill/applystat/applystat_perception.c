class PNV_PerceptionAlerter
{
    ref map<string, float> m_LastAlertAt;
    ref map<string, bool>  m_ActiveScans;
    int m_ScanMs;
    int m_CooldownMs;

    void PNV_PerceptionAlerter()
    {
        m_LastAlertAt = new map<string, float>();
        m_ActiveScans = new map<string, bool>();
        m_ScanMs = 1000;       // check every 1 second
        m_CooldownMs = 15000;  // 15s cooldown per player
    }

    void StartFor(PlayerBase player, PlayerIdentity id)
    {
        if (!player || !id) return;
        string key = id.GetId();

        if (m_ActiveScans.Contains(key)) return; // already active
        m_ActiveScans.Set(key, true);

        // Begin periodic scanning for this player
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(ScanLoop, m_ScanMs, true, player, id);
        Print("[PNV] Started perception scan for " + id.GetName());
    }

    void StopFor(PlayerIdentity id)
    {
        if (!id) return;
        string key = id.GetId();
        if (m_ActiveScans.Contains(key))
        {
            m_ActiveScans.Remove(key);
            GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(ScanLoop);
            Print("[PNV] Stopped perception scan for " + id.GetName());
        }
    }

    void ScanLoop(PlayerBase player, PlayerIdentity id)
    {
        if (!player || !id || !player.IsAlive())
        {
            // player gone / identity lost - stop the repeating scan and clean up
            GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(ScanLoop);
            if (id)
                m_ActiveScans.Remove(id.GetId());
            return;
        }

        string key = id.GetId();
        if (!m_ActiveScans.Contains(key)) return; // stopped manually or disconnected

        PnvServerPlayerData data = PnvPlayerDataServer.GetInstance().GetPlayerData(id);
        if (!data) return; // data not loaded (e.g. mid-disconnect) - skip this tick

        int per = data.special.perception;
        per = Math.Clamp(per, 1, 10);

        float radius = PerceptionToRadiusMeters(per);
        vector pos = player.GetPosition();

        float now = GetGame().GetTime();
        bool danger = IsDangerWithin(pos, radius, player);

        if (danger)
        {
            bool canSend = true;
            if (m_LastAlertAt.Contains(key))
            {
                float last = m_LastAlertAt.Get(key);
                if (now - last < m_CooldownMs)
                    canSend = false;
            }

            if (canSend)
            {
                ScriptRPC rpc = new ScriptRPC();
                rpc.Write("You Sense Danger");
                rpc.Send(player, 900050, true, id);
                m_LastAlertAt.Set(key, now);
            }
        }
    }

    float PerceptionToRadiusMeters(int per)
    {
        return 25.9 + (per - 1) * 3.66;
    }

    bool IsDangerWithin(vector center, float radius, PlayerBase self)
    {
        array<Object> objs = new array<Object>();
        GetGame().GetObjectsAtPosition(center, radius, objs, null);

        foreach (Object o : objs)
        {
            PlayerBase p = PlayerBase.Cast(o);
            if (p && p.IsAlive() && p != self) return true;

            ZombieBase z = ZombieBase.Cast(o);
            if (z && z.IsAlive()) return true;

            AnimalBase a = AnimalBase.Cast(o);
            if (a && a.IsAlive()) return true;
        }
        return false;
    }
}