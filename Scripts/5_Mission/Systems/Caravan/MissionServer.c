// Server RPC endpoints for the Caravan minigame. All game logic lives in
// CaravanServer; this only registers the endpoints and unpacks the parameters.

modded class MissionServer
{
    override void OnInit()
    {
        super.OnInit();
        CaravanServer.EnsureInit();
        GetRPCManager().AddRPC("PNV_Caravan", "RPCCaravanStart", this, SingeplayerExecutionType.Server);
        GetRPCManager().AddRPC("PNV_Caravan", "RPCCaravanMove", this, SingeplayerExecutionType.Server);
        GetRPCManager().AddRPC("PNV_Caravan", "RPCCaravanLeave", this, SingeplayerExecutionType.Server);
        Print("[PNV_Caravan] Server caravan handler initialized.");
    }

    // Client -> server: sit down. target = the NPC or deck box used to start the game.
    void RPCCaravanStart(CallType type, ref ParamsReadContext ctx, ref PlayerIdentity sender, ref Object target)
    {
        Param2<string, int> req = new Param2<string, int>("", 0);
        if (!ctx.Read(req) || !sender)
            return;
        PlayerBase player = PlayerBase.Cast(sender.GetPlayer());
        if (!player)
            return;
        CaravanServer.RequestStart(player, sender, req.param1, req.param2, target);
    }

    // Client -> server: play / discard / clear (option, hand index, track, slot).
    void RPCCaravanMove(CallType type, ref ParamsReadContext ctx, ref PlayerIdentity sender, ref Object target)
    {
        Param4<int, int, int, int> req = new Param4<int, int, int, int>(0, -1, -1, -1);
        if (!ctx.Read(req) || !sender)
            return;
        CaravanServer.HandleMove(sender, req.param1, req.param2, req.param3, req.param4);
    }

    // Client -> server: left the table (forfeits an unfinished game).
    void RPCCaravanLeave(CallType type, ref ParamsReadContext ctx, ref PlayerIdentity sender, ref Object target)
    {
        Param1<int> req = new Param1<int>(0);
        if (!ctx.Read(req) || !sender)
            return;
        CaravanServer.Leave(sender);
    }

    // Computer opponent turn timer (CaravanServer asks for it; CallLater needs an instance method).
    void CaravanScheduleAI(string uid, int delayMs)
    {
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(CaravanAITick, delayMs, false, uid);
    }

    void CaravanAITick(string uid)
    {
        CaravanServer.AITick(uid);
    }

    override void InvokeOnDisconnect(PlayerBase player)
    {
        super.InvokeOnDisconnect(player);
        CaravanServer.OnDisconnect(player);
    }
}
