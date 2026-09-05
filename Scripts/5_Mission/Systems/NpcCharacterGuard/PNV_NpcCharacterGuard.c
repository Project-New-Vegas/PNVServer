//============================================================
// PNV NPC-character guard  (server)
//
// THE PROBLEM
// Our dialogue/trade NPCs derive from a playable survivor (SurvivorM_Mirek) and
// their script class is DialogueSourceNPC -> PNV_NPC_Base -> PNV_NotPlayerBase ->
// ManBase, which is a Man but NOT a PlayerBase. If a player's CHARACTER is ever
// one of those types, every MissionServer client event narrows the entity to
// PlayerBase, gets null, logs "<Event>: Player is empty" and returns:
//
//   ClientReadyEventTypeID        -> never enters the world properly
//   ClientDisconnectedEventTypeID -> PlayerDisconnected() never runs, so
//                                    GetHive().CharacterExit() never unlocks the
//                                    character ("you are already playing on this
//                                    server") and HandleBody() never removes the
//                                    body, which stands there as a talkable merchant.
//
// Keeping the NPC configs at scope = 1 (see PNV/Objects/Special/Merchants/config.cpp)
// PREVENTS new cases by keeping them out of ListAvailableCharacters(). It cannot
// REPAIR a character already persisted as an NPC type: a returning player's entity
// is restored by the hive from its stored type, with no whitelist involved, so such
// a character re-bricks on every single login, forever.
//
// THE FIX
// Intercept the client events before vanilla narrows the type. The engine hands us
// the entity as a Man -- ClientReadyEventParams / ClientRespawnEventParams /
// ClientReconnectEventParams are all Param2<PlayerIdentity, Man>, and
// ClientDisconnectedEventParams is Param4<PlayerIdentity, Man, int, bool> -- so the
// entity is available; vanilla just loses it on the cast.
//
//   on connect/respawn/reconnect : rebuild the character as a real survivor in
//                                  place, then hand the FIXED params to vanilla so
//                                  all its follow-up work runs normally.
//   on disconnect                : release the hive lock and delete the body, so at
//                                  minimum the player is never locked out.
//
// Hive.CharacterExit() takes a Man, not a PlayerBase, so the DB unlock is legal for
// the broken entity. Nothing here calls CharacterKill(): once a valid PlayerBase is
// selected for the identity, the hive saves THAT character over the NPC record, so
// the repair is self-healing.
//
// NOTE ON DATA LOSS: a rebuilt character is a FRESH spawn. The gear on the NPC
// entity is not transferred. That is a deliberate first-pass choice -- the old
// character was unplayable either way, and moving inventory between a Man and a new
// PlayerBase is a much larger, riskier change. Better a naked spawn than a
// permanent lockout.
//
// ClientNewEventTypeID is deliberately NOT handled: its params carry the identity,
// position and serializer rather than the entity, so there is nothing to repair
// here. New characters are protected upstream instead:
//   layer 1 - PNV/Scripts/3_Game/Dialogue/PNV_PlayableCharacterFilter.c removes the
//             NPC types from the playable list the moment the engine builds it, so
//             CreateRandomPlayer() and the OnClientNewEvent whitelist never see them;
//   layer 2 - the CreateCharacter override below substitutes a real survivor if an
//             NPC type reaches character creation anyway (stale client build, spawn
//             preset naming one, a future code path). It should never fire; when it
//             does, its Print line is the proof that layer 1 has a hole.
// This file is layer 3: repair of characters already persisted as NPC types.
//============================================================
modded class MissionServer
{
	/**
	 * Layer 2: the single choke point every new-character path ends in (random pick,
	 * menu choice, spawn presets). Never let an NPC type through it.
	 */
	override PlayerBase CreateCharacter(PlayerIdentity identity, vector pos, ParamsReadContext ctx, string characterName)
	{
		if (PNV_CharCreatorServer.IsNpcType(characterName))
		{
			bool male = GetGame().IsKindOf(characterName, "SurvivorMale_Base");
			string replacement = PNV_SafeSurvivorType(male);

			string uid = "<no identity>";
			if (identity)
				uid = identity.GetId();

			string msg = "[PNV_NpcGuard] CreateCharacter asked for NPC type " + characterName + " for " + uid;
			msg = msg + " -- substituting " + replacement + ". The playable-list filter should have prevented this; check PNV_PlayableCharacterFilter.";
			Print(msg);

			characterName = replacement;
		}

		return super.CreateCharacter(identity, pos, ctx, characterName);
	}

	override void OnEvent(EventType eventTypeId, Param params)
	{
		Param effectiveParams = params;

		if (eventTypeId == ClientReadyEventTypeID || eventTypeId == ClientRespawnEventTypeID || eventTypeId == ClientReconnectEventTypeID)
		{
			Param2<PlayerIdentity, Man> joinParams;
			if (Class.CastTo(joinParams, params) && PNV_IsBrickedCharacter(joinParams.param2))
			{
				PlayerBase repaired = PNV_RepairBrickedCharacter(joinParams.param1, joinParams.param2);
				if (!repaired)
					return;		// could not rebuild; do not let vanilla run on a null

				effectiveParams = new Param2<PlayerIdentity, Man>(joinParams.param1, repaired);
			}
		}
		else if (eventTypeId == ClientDisconnectedEventTypeID)
		{
			Param4<PlayerIdentity, Man, int, bool> discoParams;
			if (Class.CastTo(discoParams, params))
			{
				PlayerBase healthy;
				if (!Class.CastTo(healthy, discoParams.param2))
				{
					// Vanilla is about to hit its `if (!player) return;` and bail
					// SILENTLY -- it reports this with Debug.Log, which is suppressed
					// unless logging is enabled, which is why these disconnects leave
					// no trace at all in the script log. Print it loudly instead: the
					// two cases below need completely different remedies and only the
					// log can tell them apart.
					PNV_ReportBrickedDisconnect(discoParams.param1, discoParams.param2);

					if (discoParams.param2)
					{
						// The entity exists but is not a PlayerBase. CharacterExit()
						// takes a Man, so the DB lock CAN be released here.
						PNV_ReleaseBrickedCharacter(discoParams.param1, discoParams.param2);
						return;
					}

					// param2 is null: the character entity was never created (its
					// load failed). There is NO script route to CharacterExit --
					// every Hive unlock call requires a Man. The character stays
					// locked until the server restarts. Fall through so vanilla
					// still runs its own bookkeeping.
				}
			}
		}

		super.OnEvent(eventTypeId, effectiveParams);
	}

	/**
	 * Say out loud, via Print (NOT Debug.Log), that a disconnect arrived with a
	 * character vanilla cannot use. Distinguishes the two cases explicitly.
	 */
	protected void PNV_ReportBrickedDisconnect(PlayerIdentity identity, Man character)
	{
		string uid = "<no identity>";
		if (identity)
			uid = identity.GetId();

		// NOTE: Enforce cannot continue a string concatenation onto the next line
		// inside a call -- a line beginning with `+` is a syntax error ("Expected
		// ',' or ')', not a 'uid'"). Vanilla never does it anywhere in its script
		// codebase. Build long messages up in statements instead of wrapping the
		// expression across lines.
		if (!character)
		{
			string noEntityMsg = "[PNV_NpcGuard] DISCONNECT with NO character entity for " + uid;
			noEntityMsg = noEntityMsg + " -- character load never completed. CharacterExit cannot be called";
			noEntityMsg = noEntityMsg + " (Hive needs a Man), so this UID stays locked until server restart.";
			Print(noEntityMsg);
			return;
		}

		Print("[PNV_NpcGuard] DISCONNECT with non-PlayerBase character " + character.GetType() + " for " + uid + " -- releasing the DB lock by hand.");
	}

	//! A character entity that exists as a Man but is not a PlayerBase. That is
	//! exactly the state vanilla cannot handle.
	protected bool PNV_IsBrickedCharacter(Man character)
	{
		if (!character)
			return false;

		PlayerBase healthy;
		if (Class.CastTo(healthy, character))
			return false;

		return true;
	}

	/**
	 * Replace a bricked character with a real survivor of the same sex, in place.
	 * Mirrors PNV_CharCreatorServer.EnforceRace(): delete, CreatePlayer, SelectPlayer.
	 */
	protected PlayerBase PNV_RepairBrickedCharacter(PlayerIdentity identity, Man broken)
	{
		if (!identity || !broken)
			return null;

		string brokenType = broken.GetType();
		vector pos = broken.GetPosition();

		// Sex has to come from the config: IsMale() lives on PlayerBase, which this
		// entity is not.
		bool male = GetGame().IsKindOf(brokenType, "SurvivorMale_Base");
		string replacement = PNV_SafeSurvivorType(male);

		Print("[PNV_NpcGuard] Bricked character " + brokenType + " for " + identity.GetId() + " -> rebuilding as " + replacement);

		GetGame().ObjectDelete(broken);

		PlayerBase rebuilt = PlayerBase.Cast(GetGame().CreatePlayer(identity, replacement, pos, 0, "NONE"));
		if (!rebuilt)
		{
			Print("[PNV_NpcGuard] REBUILD FAILED for " + identity.GetId() + " (" + replacement + ")");
			return null;
		}

		GetGame().SelectPlayer(identity, rebuilt);
		Print("[PNV_NpcGuard] Rebuilt " + identity.GetId() + " as " + replacement);
		return rebuilt;
	}

	/**
	 * Do by hand what PlayerDisconnected() would have done, for an entity vanilla
	 * refuses to touch: unlock the character in the DB and remove the body.
	 * CharacterExit() accepts a Man, so this is legal for the NPC entity.
	 */
	protected void PNV_ReleaseBrickedCharacter(PlayerIdentity identity, Man broken)
	{
		string uid = "";
		if (identity)
			uid = identity.GetId();

		Print("[PNV_NpcGuard] Releasing bricked character " + broken.GetType() + " for " + uid);

		if (GetHive())
			GetHive().CharacterExit(broken);

		GetGame().ObjectDelete(broken);

		if (identity)
			GetGame().DisconnectPlayer(identity, uid);
	}

	/**
	 * A character type that is safe to spawn a player as: playable, not one of our
	 * NPCs, and not an access-gated ghoul.
	 *
	 * The NPC test is the PNVDialogue config marker, the same discriminator
	 * PNV_CharacterCreatorMenu.IsNpcType() uses on the client. Belt and braces: if
	 * an NPC ever leaks back into ListAvailableCharacters(), this must not hand one
	 * straight back.
	 */
	protected string PNV_SafeSurvivorType(bool male)
	{
		// Hold a strong local reference before iterating -- Enforce frees an unowned
		// temporary mid-loop.
		TStringArray characters = g_Game.ListAvailableCharacters();
		if (characters)
		{
			foreach (string charType : characters)
			{
				if (charType == "")
					continue;

				if (GetGame().ConfigIsExisting("CfgVehicles " + charType + " PNVDialogue"))
					continue;

				if (PNV_CharCreatorServer.IsGhoulType(charType))
					continue;

				if (GetGame().IsKindOf(charType, "SurvivorMale_Base") == male)
					return charType;
			}
		}

		if (male)
			return "SurvivorM_Mirek";

		return "SurvivorF_Linda";
	}
}
