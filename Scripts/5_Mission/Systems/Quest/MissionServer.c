// Server-authoritative RPC handler for the quest system. Registers the PNV_Quest
// endpoints, hands work to QuestServer, and pushes each player their quest view
// when they become ready. Mirrors the trade handler's structure.

modded class MissionServer
{
    override void OnInit()
    {
        super.OnInit();
        QuestServer.EnsureInit();

        GetRPCManager().AddRPC("PNV_Quest", "RPCAcceptQuest", this, SingeplayerExecutionType.Server);
        GetRPCManager().AddRPC("PNV_Quest", "RPCAdvanceStage", this, SingeplayerExecutionType.Server);
        GetRPCManager().AddRPC("PNV_Quest", "RPCCompleteObjective", this, SingeplayerExecutionType.Server);
        GetRPCManager().AddRPC("PNV_Quest", "RPCReportObjective", this, SingeplayerExecutionType.Server);
        GetRPCManager().AddRPC("PNV_Quest", "RPCRevertObjective", this, SingeplayerExecutionType.Server);
        GetRPCManager().AddRPC("PNV_Quest", "RPCSetTrackedQuest", this, SingeplayerExecutionType.Server);
        GetRPCManager().AddRPC("PNV_Quest", "RPCRequestQuestView", this, SingeplayerExecutionType.Server);
        Print("[PNV_Quest] Server quest handler initialized.");
    }

    override void OnClientReadyEvent(PlayerIdentity identity, PlayerBase player)
    {
        super.OnClientReadyEvent(identity, player);
        if (identity)
            QuestServer.SendView(identity, identity.GetId());
    }

    void RPCAcceptQuest(CallType type, ref ParamsReadContext ctx, ref PlayerIdentity sender, ref Object target)
    {
        Param1<string> req = new Param1<string>("");
        if (!ctx.Read(req) || !sender)
            return;
        PlayerBase player = PlayerBase.Cast(sender.GetPlayer());
        if (!player)
            return;
        QuestServer.AcceptQuest(player, sender, sender.GetId(), req.param1);
    }

    void RPCAdvanceStage(CallType type, ref ParamsReadContext ctx, ref PlayerIdentity sender, ref Object target)
    {
        Param2<string, int> req = new Param2<string, int>("", 0);
        if (!ctx.Read(req) || !sender)
            return;
        PlayerBase player = PlayerBase.Cast(sender.GetPlayer());
        if (!player)
            return;
        QuestServer.AdvanceStage(player, sender, sender.GetId(), req.param1, req.param2);
    }

    void RPCCompleteObjective(CallType type, ref ParamsReadContext ctx, ref PlayerIdentity sender, ref Object target)
    {
        Param2<string, int> req = new Param2<string, int>("", 0);
        if (!ctx.Read(req) || !sender)
            return;
        PlayerBase player = PlayerBase.Cast(sender.GetPlayer());
        if (!player)
            return;
        QuestServer.ForceCompleteObjective(player, sender, sender.GetId(), req.param1, req.param2);
    }

    void RPCReportObjective(CallType type, ref ParamsReadContext ctx, ref PlayerIdentity sender, ref Object target)
    {
        Param2<string, int> req = new Param2<string, int>("", 0);
        if (!ctx.Read(req) || !sender)
            return;
        PlayerBase player = PlayerBase.Cast(sender.GetPlayer());
        if (!player)
            return;
        QuestServer.TryCompleteObjective(player, sender, sender.GetId(), req.param1, req.param2);
    }

    void RPCRevertObjective(CallType type, ref ParamsReadContext ctx, ref PlayerIdentity sender, ref Object target)
    {
        Param2<string, int> req = new Param2<string, int>("", 0);
        if (!ctx.Read(req) || !sender)
            return;
        PlayerBase player = PlayerBase.Cast(sender.GetPlayer());
        if (!player)
            return;
        QuestServer.RevertObjectiveIfUnbacked(player, sender, sender.GetId(), req.param1, req.param2);
    }

    void RPCSetTrackedQuest(CallType type, ref ParamsReadContext ctx, ref PlayerIdentity sender, ref Object target)
    {
        Param1<string> req = new Param1<string>("");
        if (!ctx.Read(req) || !sender)
            return;
        QuestServer.SetTracked(sender, sender.GetId(), req.param1);
    }

    void RPCRequestQuestView(CallType type, ref ParamsReadContext ctx, ref PlayerIdentity sender, ref Object target)
    {
        Param1<int> req = new Param1<int>(0);
        if (!ctx.Read(req) || !sender)
            return;
        QuestServer.SendView(sender, sender.GetId());
    }
}
