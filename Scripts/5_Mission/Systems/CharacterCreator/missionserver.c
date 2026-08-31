//============================================================
// PNV Character Creator - server mission glue
//
// Registers the RPCs, answers auth requests (chunked JSON, like the trade
// system), stashes the chosen appearance, and on the fresh custom-respawn
// character enforces the ghoul lock + applies the clothing/beard.
//============================================================
modded class MissionServer
{
	// Per-player reassembly of the chunked appearance JSON (client -> server).
	ref map<string, string>	m_CCApplyAccum;
	ref map<string, int>	m_CCApplyGot;

	override void OnInit()
	{
		super.OnInit();

		PNV_CharCreatorServer.EnsureInit();
		m_CCApplyAccum = new map<string, string>;
		m_CCApplyGot = new map<string, int>;

		GetRPCManager().AddRPC(PNV_CC_RPC, "RPCRequestAuth", this, SingeplayerExecutionType.Server);
		GetRPCManager().AddRPC(PNV_CC_RPC, "RPCApplyAppearance", this, SingeplayerExecutionType.Server);

		// Watch settings.json so the master switch can be flipped on a live server.
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(PNV_CCPollSettings, PNV_CC_SETTINGS_POLL_MS, true);

		Print("[PNV_CharCreator] Server mission glue initialized.");
	}

	//! Poll settings.json and, the moment the master switch changes, push the new
	//! value to everyone already connected.
	//!
	//! The push is the important half: a client decides whether to open the Gene
	//! Projector from its CACHED flag, so it has to learn about the change BEFORE
	//! the player clicks "Custom". Without this the client opens the menu on a
	//! stale flag and only finds out afterwards.
	void PNV_CCPollSettings()
	{
		if (!PNV_CharCreatorServer.ReloadSettings())
			return;	// unchanged (or unreadable) - nothing to tell anyone

		array<Man> players = new array<Man>;
		GetGame().GetPlayers(players);

		int pushed = 0;
		foreach (Man m : players)
		{
			if (m && m.GetIdentity())
			{
				SendAuthTo(m.GetIdentity());
				pushed++;
			}
		}

		Print("[PNV_CharCreator] settings change pushed to " + pushed + " client(s).");
	}

	//! Push the authorization + settings to a client as soon as it is in-game.
	//!
	//! The client needs the settings.json master switch BEFORE the player clicks
	//! "Custom" on the respawn dialogue - the menu-open request would arrive too
	//! late to decide whether the menu should open at all. Sending it on connect
	//! means the flag is cached long before the first death.
	override void OnClientReadyEvent(PlayerIdentity identity, PlayerBase player)
	{
		super.OnClientReadyEvent(identity, player);

		if (identity)
			SendAuthTo(identity);
	}

	// Client -> server: give me my authorization + clothing pools.
	void RPCRequestAuth(CallType type, ref ParamsReadContext ctx, ref PlayerIdentity sender, ref Object target)
	{
		Param1<int> req = new Param1<int>(0);
		if (!ctx.Read(req) || !sender)
			return;

		SendAuthTo(sender);
	}

	//! Build this player's auth/settings reply and send it (chunked).
	protected void SendAuthTo(PlayerIdentity id)
	{
		PNV_CCAuthResult res = PNV_CharCreatorServer.BuildAuthResult(id);
		string json = "";
		string aerr;
		JsonFileLoader<PNV_CCAuthResult>.MakeData(res, json, aerr, false);
		SendAuthChunks(id, json);
	}

	//! Send the auth JSON in 400-char chunks (mirrors the trade snapshot).
	protected void SendAuthChunks(PlayerIdentity id, string json)
	{
		int len = json.Length();
		int size = 400;
		int total = len / size;
		if (len % size != 0 || total == 0)
			total = total + 1;

		for (int i = 0; i < total; i++)
		{
			int start = i * size;
			int take = size;
			if (start + take > len)
				take = len - start;

			string chunk = json.Substring(start, take);
			GetRPCManager().SendRPC(PNV_CC_RPC, "RPCAuthResult", new Param3<int, int, string>(i, total, chunk), true, id);
		}
	}

	// Client -> server: the chosen clothing + beard (chunked JSON, reassembled here).
	void RPCApplyAppearance(CallType type, ref ParamsReadContext ctx, ref PlayerIdentity sender, ref Object target)
	{
		Param3<int, int, string> data = new Param3<int, int, string>(0, 0, "");
		if (!ctx.Read(data) || !sender)
			return;

		string uid = sender.GetId();
		int idx = data.param1;
		int total = data.param2;
		string chunk = data.param3;

		string acc = "";
		int got = 0;
		if (idx > 0)
		{
			m_CCApplyAccum.Find(uid, acc);
			m_CCApplyGot.Find(uid, got);
		}
		acc = acc + chunk;
		got = got + 1;
		m_CCApplyAccum.Set(uid, acc);
		m_CCApplyGot.Set(uid, got);

		if (got >= total)
		{
			Print("[PNV_CharCreator] apply JSON (" + acc.Length() + " chars): " + acc);
			PNV_CCApply apply = new PNV_CCApply();
			string perr;
			if (acc != "" && JsonFileLoader<PNV_CCApply>.LoadData(acc, apply, perr))
				PNV_CharCreatorServer.SetPending(uid, apply);
			else
				Print("[PNV_CharCreator] apply JSON parse FAILED: " + perr);
			m_CCApplyAccum.Set(uid, "");
			m_CCApplyGot.Set(uid, 0);
		}
	}

	override PlayerBase OnClientNewEvent(PlayerIdentity identity, vector pos, ParamsReadContext ctx)
	{
		PlayerBase player = super.OnClientNewEvent(identity, pos, ctx);

		if (player && identity)
		{
			// Enforce the ghoul lock first (may rebuild as a human), then apply the
			// chosen appearance to whichever character survives. When a rebuild
			// happens the ORIGINAL player is deleted, so return the effective one.
			PlayerBase eff = PNV_CharCreatorServer.EnforceRace(player);
			if (!eff)
				eff = player;

			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(eff.PNV_CCApplyDeferred, 1500, false);
			return eff;
		}

		return player;
	}
}
