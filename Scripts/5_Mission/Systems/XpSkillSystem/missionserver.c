modded class MissionServer
{
    void MissionServer()
    {
        // just load config at server start to make sure the json is generated (if not already done)
        PnvServerConfig.GetConfig();
        PnvServerSkillSystemLogger.Log("Loaded config.");
    }

	override void InvokeOnConnect(PlayerBase player, PlayerIdentity identity)
    {
        super.InvokeOnConnect(player, identity);

        PnvPlayerDataServer.GetInstance().SendPlayerData(player);
        PnvServerConfig.SendConfig(player);
    }
};