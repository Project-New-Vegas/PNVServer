modded class PlayerBase
{
    override void EEKilled(Object killer)
    {
        super.EEKilled(killer);

        if (GetGame().IsServer())
		{
            // check config flag before resetting player data
            if (PnvServerConfig.GetConfig().resetOnDeathEnabled)
            {
                PnvPlayerDataServer.GetInstance().ResetPlayerData(this);
            }
        }
    }
}