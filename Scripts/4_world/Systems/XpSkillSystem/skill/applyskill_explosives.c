// -------------------------------------------------------------
// Safer disarming: Landmines
// -------------------------------------------------------------
modded class ActionDisarmMine
{
    override void OnFinishProgressServer(ActionData action_data)
    {
        PlayerBase player = PlayerBase.Cast(action_data.m_Player);
        if (!player) return;

        PnvServerPlayerData playerData = PnvPlayerDataServer.GetInstance().GetPlayerData(player.GetIdentity());
        if (!playerData)
        {
            super.OnFinishProgressServer(action_data);
            return;
        }

        int explosivesSkill = playerData.GetExplosivesSkill();
        LandMineTrap mine = LandMineTrap.Cast(action_data.m_Target.GetObject());
        ToolBase tool = ToolBase.Cast(action_data.m_MainItem);

        if (!mine) return;

        // -------------------------
        // Skill gates
        // -------------------------
        if (explosivesSkill < 25)
        {
            // Guaranteed fail → detonate the mine
            mine.Explode(DamageType.EXPLOSION);
            return;
        }
        else if (explosivesSkill < 50)
        {
            mine.Disarm(); // disarm mine
            mine.DeleteSafe(); // remove it from the world
            return;
        }
        else if (explosivesSkill < 75)
        {
            mine.Disarm(); // disarm mine
            return;
        }
        else // 75+ Mastery
        {
            // Silent disarm
            Param1<bool> silent = new Param1<bool>(false);
            GetGame().RPCSingleParam(mine, SoundTypeMine.DISARMING, silent, true);

            mine.Disarm(); // safely disarmed

            // Reduced tool damage (half)
            if (tool)
                MiscGameplayFunctions.DealAbsoluteDmg(tool, 1); // normal = 2
        }
    }
}

// -------------------------------------------------------------
// Safer disarming: Explosives (IEDs, C4, etc.)
// -------------------------------------------------------------
modded class ActionDisarmExplosive
{
    override void OnFinishProgressServer(ActionData action_data)
    {
        PlayerBase player = PlayerBase.Cast(action_data.m_Player);
        if (!player) return;

        PnvServerPlayerData playerData = PnvPlayerDataServer.GetInstance().GetPlayerData(player.GetIdentity());
        if (!playerData)
        {
            super.OnFinishProgressServer(action_data);
            return;
        }

        int explosivesSkill = playerData.GetExplosivesSkill();
        ExplosivesBase explosive = ExplosivesBase.Cast(action_data.m_Target.GetObject());
        ToolBase tool = ToolBase.Cast(action_data.m_MainItem);

        if (!explosive) return;

        // -------------------------
        // Skill gates
        // -------------------------
        if (explosivesSkill < 25)
        {
            explosive.SetHealth("", "", 0.0); // explode
            return;
        }
        else if (explosivesSkill < 50)
        {
            explosive.Disarm(false); // disabled
            explosive.DeleteSafe(); // remove it from the world
            return;
        }
        else if (explosivesSkill < 75)
        {
            super.OnFinishProgressServer(action_data); // recover explosive
            return;
        }
        else // 75+ Mastery
        {
            // Silent disarm
            explosive.StopItemSoundServer(SoundConstants.ITEM_EXPLOSIVE_DISARM);

            explosive.Disarm(false); // safely disabled instead of exploding

            // Reduced tool damage (half)
            if (tool)
                MiscGameplayFunctions.DealAbsoluteDmg(tool, UADamageApplied.DEFUSE_TOOLS / 2);
        }
    }
}