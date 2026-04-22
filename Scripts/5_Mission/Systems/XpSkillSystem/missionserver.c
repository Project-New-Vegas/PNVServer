modded class MissionServer
{
    ref PNV_PerceptionAlerter m_PnvAlerter; //New Line

    void MissionServer()
    {
        // just load config at server start to make sure the json is generated (if not already done)
        FalloutLockpicking.GetInstance();
        PnvServerConfig.GetConfig();
        PnvPlayerDataServer.GetInstance();
        PnvServerSkillSystemLogger.Log("Loaded config.");

        //New
        m_PnvAlerter = new PNV_PerceptionAlerter();
        Print("[PNV] Perception system initialized.");
    }

	override void InvokeOnConnect(PlayerBase player, PlayerIdentity identity)
    {
        super.InvokeOnConnect(player, identity);

        PnvPlayerDataServer.GetInstance().SendPlayerData(player);
        PnvServerConfig.SendConfig(player);
    }

    //New Below
    override void OnClientReadyEvent(PlayerIdentity identity, PlayerBase player)
    {
        super.OnClientReadyEvent(identity, player);
        if (player && identity && m_PnvAlerter && PnvServerConfig.GetConfig().perceptionEnabled)
        {
            m_PnvAlerter.StartFor(player, identity);
        }
    }

    override void InvokeOnDisconnect(PlayerBase player)
    {
        super.InvokeOnDisconnect(player);
        if (player && m_PnvAlerter)
        {
            PlayerIdentity id = player.GetIdentity();
            if (id) m_PnvAlerter.StopFor(id);
        }
    }
};