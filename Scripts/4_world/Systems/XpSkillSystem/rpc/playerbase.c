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
			case PNV_SERVER_PERK_PICK_TYPE:
            {
                Param2<string, int> perkParams;
                if (!ctx.Read(perkParams) || !sender)
                {
                    return;
                }

                PnvPlayerDataServer.GetInstance().PickPerk(sender, perkParams.param1, perkParams.param2);
                break;
            }
			case PNV_SERVER_DIALOGUE_GRANT_PERK_TYPE:
            {
                Param3<string, int, int> grantParams;
                if (!ctx.Read(grantParams) || !sender)
                {
                    return;
                }

                PnvPlayerDataServer.GetInstance().GrantPerkFromDialogue(sender, grantParams.param1, grantParams.param2, grantParams.param3);
                break;
            }
        }
    }
}