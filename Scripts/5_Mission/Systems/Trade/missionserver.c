// Server-authoritative handler for the trading system. Lives in PNVServer because
// it needs the authoritative Barter skill (PnvPlayerDataServer) to recompute and
// validate prices. The shared trade logic (TradeMerchantState / TradeManager /
// TradeCurrencyRegistry) lives in PNV; this class only supplies the player, the
// authoritative Barter value, and the RPC transport.

// One active barter session (a player currently viewing a merchant), used to push
// live stock refreshes to other shoppers after a transaction.
class TradeViewer
{
    PlayerBase player;
    PlayerIdentity identity;
    string tradeId;
}

modded class MissionServer
{
    ref map<string, ref TradeViewer> m_TradeViewers;

    override void OnInit()
    {
        super.OnInit();
        m_TradeViewers = new map<string, ref TradeViewer>;

        TradeJsonLoader.InitProfileConfig();
        TradeMerchantState.EnsureInit();

        GetRPCManager().AddRPC("PNV_Trade", "RPCRequestTradeStock", this, SingeplayerExecutionType.Server);
        GetRPCManager().AddRPC("PNV_Trade", "RPCSubmitBasket", this, SingeplayerExecutionType.Server);
        GetRPCManager().AddRPC("PNV_Trade", "RPCSetPriceModifier", this, SingeplayerExecutionType.Server);
        GetRPCManager().AddRPC("PNV_Trade", "RPCUnlockTier", this, SingeplayerExecutionType.Server);

        // Periodic restock check (the state class only acts when an interval elapses).
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(TradeRestockTick, 60000, true);
        Print("[PNV_Trade] Server trade handler initialized.");
    }

    void TradeRestockTick()
    {
        TradeMerchantState.RestockTick();
    }

    // Client -> server: requesting a merchant's current, tier-filtered stock.
    void RPCRequestTradeStock(CallType type, ref ParamsReadContext ctx, ref PlayerIdentity sender, ref Object target)
    {
        Param1<string> req = new Param1<string>("");
        if (!ctx.Read(req) || !sender)
            return;
        string tradeId = req.param1;
        PlayerBase player = PlayerBase.Cast(sender.GetPlayer());
        if (!player)
            return;

        // Track this viewer for live refreshes.
        TradeViewer v = new TradeViewer();
        v.player = player;
        v.identity = sender;
        v.tradeId = tradeId;
        m_TradeViewers.Set(sender.GetId(), v);

        SendSnapshot(player, sender, tradeId);
    }

    // Client -> server: commit a staged basket.
    void RPCSubmitBasket(CallType type, ref ParamsReadContext ctx, ref PlayerIdentity sender, ref Object target)
    {
        Param1<string> req = new Param1<string>("");
        if (!ctx.Read(req) || !sender)
            return;
        PlayerBase player = PlayerBase.Cast(sender.GetPlayer());
        if (!player)
            return;

        int barter = 0;
        PnvServerPlayerData pd = PnvPlayerDataServer.GetInstance().GetPlayerData(sender);
        if (pd)
            barter = pd.GetBarterSkill();

        string msg;
        string basketJson = req.param1;
        int code = TradeMerchantState.ExecuteTransaction(player, sender.GetId(), barter, basketJson, msg);

        GetRPCManager().SendRPC("PNV_Trade", "RPCTradeResult", new Param2<int, string>(code, msg), true, sender);

        // Resolve the tradeId from the basket for refreshes.
        string tradeId = "";
        TradeBasketJson basket = new TradeBasketJson();
        string perr;
        if (JsonFileLoader<TradeBasketJson>.LoadData(basketJson, basket, perr))
            tradeId = basket.tradeId;

        // Always refresh the buyer; on success also refresh other shoppers at this merchant.
        SendSnapshot(player, sender, tradeId);
        if (code == TRADE_RESULT_OK && tradeId != "")
            BroadcastRefresh(tradeId, sender.GetId());
    }

    // Client -> server: a dialogue choice applied a price modifier for this player.
    void RPCSetPriceModifier(CallType type, ref ParamsReadContext ctx, ref PlayerIdentity sender, ref Object target)
    {
        Param2<string, int> req = new Param2<string, int>("", 100);
        if (!ctx.Read(req) || !sender)
            return;
        TradeMerchantState.SetPriceModifier(sender.GetId(), req.param1, req.param2);
    }

    // Client -> server: a dialogue choice (or quest, later) unlocks a merchant tier.
    void RPCUnlockTier(CallType type, ref ParamsReadContext ctx, ref PlayerIdentity sender, ref Object target)
    {
        Param2<string, int> req = new Param2<string, int>("", 0);
        if (!ctx.Read(req) || !sender)
            return;
        TradeMerchantState.UnlockTier(sender.GetId(), req.param1, req.param2);
    }

    // Push a fresh, per-player snapshot to every other viewer at this merchant.
    void BroadcastRefresh(string tradeId, string excludeUid)
    {
        array<string> uids = m_TradeViewers.GetKeyArray();
        for (int i = 0; i < uids.Count(); i++)
        {
            if (uids.Get(i) == excludeUid)
                continue;
            TradeViewer v = m_TradeViewers.Get(uids.Get(i));
            if (!v || v.tradeId != tradeId || !v.player || !v.identity)
                continue;
            SendSnapshot(v.player, v.identity, tradeId);
        }
    }

    // Build the snapshot for this player and send it in 500-char chunks (DayZ RPCs
    // corrupt long strings - same chunking the dialogue bundle uses).
    void SendSnapshot(PlayerBase player, PlayerIdentity identity, string tradeId)
    {
        if (!identity || !player)
            return;
        string json = TradeMerchantState.BuildSnapshotJson(player, identity.GetId(), tradeId);
        int len = json.Length();

        const int CHUNK = 500;
        int total = len / CHUNK;
        if (len % CHUNK != 0)
            total = total + 1;
        if (total == 0)
            total = 1;

        int pos = 0;
        int i = 0;
        while (i < total)
        {
            int take = CHUNK;
            if (len - pos < take)
                take = len - pos;
            string chunk = "";
            if (take > 0)
                chunk = json.Substring(pos, take);
            GetRPCManager().SendRPC("PNV_Trade", "RPCTradeStockChunk", new Param3<int, int, string>(i, total, chunk), true, identity);
            pos = pos + take;
            i = i + 1;
        }
    }

    override void InvokeOnDisconnect(PlayerBase player)
    {
        super.InvokeOnDisconnect(player);
        if (player && player.GetIdentity() && m_TradeViewers)
            m_TradeViewers.Remove(player.GetIdentity().GetId());
    }
}
