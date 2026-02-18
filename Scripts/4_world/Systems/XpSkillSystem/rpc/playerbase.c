modded class PlayerBase
{
    override void OnRPC(PlayerIdentity sender, int rpc_type, ParamsReadContext ctx)
    {
        super.OnRPC(sender, rpc_type, ctx);

        switch (rpc_type)
        {
			case PNV_SERVER_SKILL_DATA_UPDATE_TYPE:
            {
                Param1<PnvServerSkillData> clientSkillParams;
                if (!ctx.Read(clientSkillParams))
                {
                    return;
                }

                PnvServerSkillSystemLogger.Log("Received skill data from client: " + sender.GetId());
                PnvPlayerDataServer.GetInstance().UpdateSkillData(sender, clientSkillParams.param1);
                LoadPNVValues();
                break;
            }
			case PNV_SERVER_SPECIAL_DATA_UPDATE_TYPE:
            {
                Param1<PnvServerSpecialData> clientSpecialParams;
                if (!ctx.Read(clientSpecialParams))
                {
                    return;
                }

                PnvServerSkillSystemLogger.Log("Received special data from client: " + sender.GetId());
                PnvPlayerDataServer.GetInstance().UpdateSpecialData(sender, clientSpecialParams.param1);
                LoadPNVValues();
                break;
            }
        }
    }
}