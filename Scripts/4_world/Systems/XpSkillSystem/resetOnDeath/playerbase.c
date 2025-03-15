modded class PlayerBase
{
    override void EEKilled(Object killer)
    {
        super.EEKilled(killer);

        if (GetGame().IsServer())
		{
            PnvPlayerDataServer.GetInstance().ResetPlayerData(this);
        }
    }
}