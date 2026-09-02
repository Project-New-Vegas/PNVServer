//============================================================
// PNV Character Creator - server-authoritative handler
//
// Lives in PNVServer (server-only). Owns the JSON config, decides ghoul
// authorization, applies the chosen clothing/beard to the freshly spawned
// character, and enforces the ghoul lock so a tampered client can't spawn a
// ghoul it isn't authorized for. Mirrors QuestServer's JSON conventions.
//
// Files (auto-created with defaults on first run):
//   $profile:ProjectNewVegas/CharacterCreator/settings.json
//   $profile:ProjectNewVegas/CharacterCreator/authorization.json
//   $profile:ProjectNewVegas/CharacterCreator/extra_clothing.json
//============================================================

// If true, an unauthorized ghoul is rebuilt as a human on spawn (anti-cheat).
// Only ever triggers for a tampered client. Set false for log-only if the
// server-side rebuild misbehaves in your build.
const bool PNV_CC_ENFORCE_REBUILD = true;

static const string PNV_CC_FOLDER        = "$profile:ProjectNewVegas/CharacterCreator";
static const string PNV_CC_SETTINGS_FILE = "$profile:ProjectNewVegas/CharacterCreator/settings.json";

// How often the server re-reads settings.json so the master switch can be flipped
// on a live server. Cheap (one small file), and admin edits are rare.
const int PNV_CC_SETTINGS_POLL_MS = 30000;
static const string PNV_CC_AUTH_FILE     = "$profile:ProjectNewVegas/CharacterCreator/authorization.json";
static const string PNV_CC_CLOTHING_FILE = "$profile:ProjectNewVegas/CharacterCreator/extra_clothing.json";

//! settings.json schema - the feature master switch.
//!
//! enableCharacterCreator = false turns the Gene Projector off completely: the
//! "Custom" button on the respawn dialogue does what vanilla does (respawn with
//! the appearance already stored in MenuDefaultCharacterData), and the server
//! ignores any appearance a client still tries to send.
class PNV_CCSettingsFile
{
	bool enableCharacterCreator;

	void PNV_CCSettingsFile()
	{
		enableCharacterCreator = true;	// on by default - matches the pre-setting behaviour
	}
}

//! authorization.json schema.
class PNV_CCAuthFile
{
	ref array<string> ghoulUids;	// Steam64 UIDs allowed to pick ghoul
	ref array<string> ghoulTypes;	// gated character types (defaults to Harold/Wendy)

	void PNV_CCAuthFile()
	{
		ghoulUids = new array<string>;
		ghoulTypes = new array<string>;
	}
}

//! extra_clothing.json schema. top/bottom/shoes are APPENDED to the vanilla
//! cfgCharacterCreation pools; the rest define brand-new slots.
class PNV_CCClothingFile
{
	ref array<string> top;
	ref array<string> bottom;
	ref array<string> shoes;

	void PNV_CCClothingFile()
	{
		top = new array<string>;
		bottom = new array<string>;
		shoes = new array<string>;
	}
}

class PNV_CharCreatorServer
{
	protected static bool						s_Init;
	protected static ref PNV_CCSettingsFile		s_Settings;
	protected static ref PNV_CCAuthFile			s_Auth;
	protected static ref PNV_CCClothingFile		s_Clothing;
	protected static ref PNV_CCConfig			s_Config;		// cached built config
	protected static ref map<string, ref PNV_CCApply>	s_Pending;	// uid -> chosen appearance

	//------------------------------------------------------------ init
	static void EnsureInit()
	{
		if (s_Init)
			return;
		s_Init = true;
		s_Pending = new map<string, ref PNV_CCApply>;

		EnsureFolder();
		LoadSettings();
		LoadAuth();
		LoadClothing();
		s_Config = BuildConfig();

		Print("[PNV_CharCreator] Server handler initialized (enabled=" + s_Settings.enableCharacterCreator + ", " + s_Auth.ghoulUids.Count() + " ghoul UIDs).");
	}

	protected static void EnsureFolder()
	{
		if (!FileExist("$profile:ProjectNewVegas"))
			MakeDirectory("$profile:ProjectNewVegas");
		if (!FileExist(PNV_CC_FOLDER))
			MakeDirectory(PNV_CC_FOLDER);
	}

	protected static void LoadSettings()
	{
		if (!FileExist(PNV_CC_SETTINGS_FILE))
		{
			s_Settings = new PNV_CCSettingsFile();
			string serr;
			JsonFileLoader<PNV_CCSettingsFile>.SaveFile(PNV_CC_SETTINGS_FILE, s_Settings, serr);
			return;
		}

		s_Settings = new PNV_CCSettingsFile();
		string err;
		if (!JsonFileLoader<PNV_CCSettingsFile>.LoadFile(PNV_CC_SETTINGS_FILE, s_Settings, err))
		{
			// First load only: there is no previous value to keep, so fall back to the
			// constructor default (enabled) rather than silently disabling the feature
			// because of a typo. ReloadSettings() keeps the previous value instead.
			Print("[PNV_CharCreator] settings.json parse error -> " + err);
			s_Settings = new PNV_CCSettingsFile();
		}
	}

	//! Master switch. When false the Gene Projector never opens client-side and the
	//! server refuses to apply any appearance, so "Custom" is plain vanilla respawn.
	static bool IsCreatorEnabled()
	{
		EnsureInit();
		return s_Settings && s_Settings.enableCharacterCreator;
	}

	//! Re-read settings.json so the switch can be flipped without a server restart.
	//! Returns true only when the effective value actually CHANGED, so the caller
	//! knows it has to push the new value to connected clients.
	//!
	//! On a missing or unparseable file the PREVIOUS value is kept - never the
	//! constructor default. Polling can easily catch the file mid-save, and a
	//! half-written file must not flip the feature back on for a cycle.
	static bool ReloadSettings()
	{
		EnsureInit();

		bool was = s_Settings && s_Settings.enableCharacterCreator;

		if (!FileExist(PNV_CC_SETTINGS_FILE))
			return false;

		PNV_CCSettingsFile fresh = new PNV_CCSettingsFile();
		string err;
		if (!JsonFileLoader<PNV_CCSettingsFile>.LoadFile(PNV_CC_SETTINGS_FILE, fresh, err))
		{
			Print("[PNV_CharCreator] settings.json reload parse error, keeping enabled=" + was + " -> " + err);
			return false;
		}

		if (fresh.enableCharacterCreator == was)
			return false;

		s_Settings = fresh;
		Print("[PNV_CharCreator] settings.json reloaded: enableCharacterCreator=" + fresh.enableCharacterCreator);
		return true;
	}

	protected static void LoadAuth()
	{
		if (!FileExist(PNV_CC_AUTH_FILE))
		{
			s_Auth = new PNV_CCAuthFile();
			s_Auth.ghoulTypes.Insert("Survivor_HaroldM");
			s_Auth.ghoulTypes.Insert("Survivor_WendyF");
			string serr;
			JsonFileLoader<PNV_CCAuthFile>.SaveFile(PNV_CC_AUTH_FILE, s_Auth, serr);
			return;
		}

		s_Auth = new PNV_CCAuthFile();
		string err;
		if (!JsonFileLoader<PNV_CCAuthFile>.LoadFile(PNV_CC_AUTH_FILE, s_Auth, err))
			Print("[PNV_CharCreator] authorization.json parse error -> " + err);

		if (!s_Auth.ghoulTypes || s_Auth.ghoulTypes.Count() == 0)
		{
			s_Auth.ghoulTypes = new array<string>;
			s_Auth.ghoulTypes.Insert("Survivor_HaroldM");
			s_Auth.ghoulTypes.Insert("Survivor_WendyF");
		}
	}

	protected static void LoadClothing()
	{
		if (!FileExist(PNV_CC_CLOTHING_FILE))
		{
			s_Clothing = BuildDefaultClothing();
			string cerr;
			JsonFileLoader<PNV_CCClothingFile>.SaveFile(PNV_CC_CLOTHING_FILE, s_Clothing, cerr);
			return;
		}

		s_Clothing = new PNV_CCClothingFile();
		string err;
		if (!JsonFileLoader<PNV_CCClothingFile>.LoadFile(PNV_CC_CLOTHING_FILE, s_Clothing, err))
			Print("[PNV_CharCreator] extra_clothing.json parse error -> " + err);
	}

	//! A small starter set of valid vanilla items so the new slots work out of the box.
	protected static PNV_CCClothingFile BuildDefaultClothing()
	{
		// Empty by default - top/bottom/shoes get their base items from
		// cfgCharacterCreation; add extra classnames per slot in extra_clothing.json.
		return new PNV_CCClothingFile();
	}

	//------------------------------------------------------------ config
	protected static PNV_CCConfig BuildConfig()
	{
		PNV_CCConfig cfg = new PNV_CCConfig();

		foreach (string g : s_Auth.ghoulTypes)
			cfg.ghoulTypes.Insert(g);

		cfg.slots.Insert(MakeSlot(PNV_CC_SLOT_TOP,    MergePool("cfgCharacterCreation top",    s_Clothing.top)));
		cfg.slots.Insert(MakeSlot(PNV_CC_SLOT_BOTTOM, MergePool("cfgCharacterCreation bottom", s_Clothing.bottom)));
		cfg.slots.Insert(MakeSlot(PNV_CC_SLOT_SHOES,  MergePool("cfgCharacterCreation shoe",   s_Clothing.shoes)));

		return cfg;
	}

	protected static PNV_CCClothingSlot MakeSlot(int slotId, array<string> items)
	{
		PNV_CCClothingSlot slot = new PNV_CCClothingSlot();
		slot.slotId = slotId;
		if (items)
		{
			foreach (string cn : items)
			{
				if (cn != "" && slot.items.Find(cn) < 0)
					slot.items.Insert(cn);
			}
		}
		return slot;
	}

	//! vanilla cfgCharacterCreation array + the JSON extras (deduped).
	protected static array<string> MergePool(string configPath, array<string> extra)
	{
		array<string> merged = new array<string>;
		g_Game.ConfigGetTextArray(configPath, merged);
		if (extra)
		{
			foreach (string cn : extra)
			{
				if (cn != "" && merged.Find(cn) < 0)
					merged.Insert(cn);
			}
		}
		return merged;
	}

	//------------------------------------------------------------ authorization
	static bool IsGhoulAuthorized(string uid)
	{
		EnsureInit();
		return s_Auth.ghoulUids && s_Auth.ghoulUids.Find(uid) >= 0;
	}

	//! Check both the Steam64 (GetPlainId) and the BE GUID (GetId) against the
	//! whitelist, so admins can put EITHER form in authorization.json. Whitespace on
	//! either side is trimmed so a stray space/newline in the JSON (a common paste
	//! error) doesn't silently break the match.
	static bool IsIdentityAuthorized(PlayerIdentity id)
	{
		EnsureInit();
		if (!id || !s_Auth.ghoulUids)
			return false;
		return UidInList(id.GetPlainId()) || UidInList(id.GetId());
	}

	//! Trimmed membership test against ghoulUids (Trim() returns a copy, it does not
	//! mutate in place - so we compare the returned values).
	protected static bool UidInList(string uid)
	{
		string want = uid.Trim();
		if (want == "")
			return false;
		foreach (string listed : s_Auth.ghoulUids)
		{
			if (listed.Trim() == want)
				return true;
		}
		return false;
	}

	static bool IsGhoulType(string type)
	{
		EnsureInit();
		return s_Auth.ghoulTypes && s_Auth.ghoulTypes.Find(type) >= 0;
	}

	//! Is this character type one of our dialogue/trade NPCs rather than a face?
	//! Keyed off the PNVDialogue config block, the same discriminator
	//! PNV_CharacterCreatorMenu.IsNpcType() uses on the client.
	static bool IsNpcType(string type)
	{
		if (type == "")
			return false;

		return GetGame().ConfigIsExisting("CfgVehicles " + type + " PNVDialogue");
	}

	static PNV_CCAuthResult BuildAuthResult(PlayerIdentity id)
	{
		EnsureInit();
		PNV_CCAuthResult res = new PNV_CCAuthResult();
		res.ghoulAuthorized = IsIdentityAuthorized(id);
		res.creatorEnabled = IsCreatorEnabled();
		res.config = s_Config;
		Print("[PNV_CharCreator] Auth for " + id.GetPlainId() + " / " + id.GetId() + " -> ghoul=" + res.ghoulAuthorized + ", enabled=" + res.creatorEnabled);
		return res;
	}

	//------------------------------------------------------------ pending appearance
	static void SetPending(string uid, PNV_CCApply apply)
	{
		EnsureInit();

		// Server-side half of the master switch: a stale or tampered client can send
		// an appearance while the feature is off, but it is never applied.
		if (!IsCreatorEnabled())
		{
			Print("[PNV_CharCreator] creator disabled - dropping appearance from " + uid);
			return;
		}

		if (uid != "")
			s_Pending.Set(uid, apply);
	}

	//! Consumed (deferred) once the fresh character is initialized.
	static void ApplyPending(PlayerBase player)
	{
		EnsureInit();
		if (!player || !player.GetIdentity())
			return;

		string uid = player.GetIdentity().GetId();
		if (!s_Pending.Contains(uid))
		{
			Print("[PNV_CharCreator] ApplyPending: no pending appearance for " + uid);
			return;
		}

		PNV_CCApply apply = s_Pending.Get(uid);
		s_Pending.Remove(uid);
		ApplyAppearance(player, apply);
	}

	//------------------------------------------------------------ apply
	//! Applies clothing + beard to the freshly spawned character. The vanilla custom
	//! respawn (EquipCharacter) only equips the creation slots (top/bottom/shoes) and
	//! ignores headgear/mask/gloves/vest, so we equip every slot here via
	//! CreateAttachmentEx (the same slot-specific call the engine uses).
	static void ApplyAppearance(PlayerBase player, PNV_CCApply apply)
	{
		if (!player || !apply)
			return;

		Print("[PNV_CharCreator] ApplyAppearance: " + apply.items.Count() + " items, beard " + apply.beardStage);

		foreach (PNV_CCApplyItem it : apply.items)
		{
			int inv = PNV_CCSlots.ToInventorySlot(it.slotId);
			if (inv < 0)
				continue;

			// Clear the slot so the result matches the selection exactly.
			EntityAI existing = player.GetInventory().FindAttachment(inv);
			if (existing)
				GetGame().ObjectDelete(existing);

			if (it.classname == "")
				continue;	// "(None)" for optional slots

			if (!GetGame().ConfigIsExisting("CfgVehicles " + it.classname))
			{
				Print("[PNV_CharCreator] skip unknown '" + it.classname + "' slot " + it.slotId);
				continue;
			}

			EntityAI created = player.GetInventory().CreateAttachmentEx(it.classname, inv);
			if (created)
				Print("[PNV_CharCreator] applied '" + it.classname + "' slot " + it.slotId);
			else
				Print("[PNV_CharCreator] CreateAttachmentEx FAILED '" + it.classname + "' slot " + it.slotId);
		}

		ApplyBeard(player, apply.beardStage);
	}

	//! Grow the fresh character's beard to 'stage' (male-only, engine-gated).
	protected static void ApplyBeard(PlayerBase player, int stage)
	{
		if (!player)
			return;
		if (stage < 0) stage = 0;
		if (stage > 3) stage = 3;

		int minutes = PNV_CCBeard.StageToMinutes(stage);
		int playtime = (int)player.StatGet(AnalyticsManagerServer.STAT_PLAYTIME);
		player.SetLastShavedSeconds(playtime - minutes * 60);

		PluginLifespan lifespan = PluginLifespan.Cast(GetPlugin(PluginLifespan));
		if (lifespan)
			lifespan.UpdateLifespan(player, true);
	}

	//------------------------------------------------------------ ghoul enforcement
	//! If the fresh character is a gated ghoul and the player isn't authorized,
	//! rebuild them as the default human of the same sex. Returns the effective
	//! player (new one if rebuilt, else the original). Only fires for tampered clients.
	static PlayerBase EnforceRace(PlayerBase player)
	{
		EnsureInit();
		if (!player)
			return player;

		PlayerIdentity id = player.GetIdentity();
		if (!id)
			return player;

		if (IsIdentityAuthorized(id))
			return player;
		if (!IsGhoulType(player.GetType()))
			return player;

		Print("[PNV_CharCreator] Unauthorized ghoul (" + player.GetType() + ") from " + id.GetId());

		if (!PNV_CC_ENFORCE_REBUILD)
			return player;

		bool male = player.IsMale();
		string humanType = DefaultHumanType(male);
		if (humanType == "")
			return player;

		vector pos = player.GetPosition();
		GetGame().ObjectDelete(player);

		PlayerBase np = PlayerBase.Cast(GetGame().CreatePlayer(id, humanType, pos, 0, "NONE"));
		if (np)
		{
			GetGame().SelectPlayer(id, np);
			Print("[PNV_CharCreator] Rebuilt as " + humanType);
			return np;
		}
		return null;
	}

	protected static string DefaultHumanType(bool male)
	{
		TStringArray chars = g_Game.ListAvailableCharacters();
		if (chars)
		{
			foreach (string t : chars)
			{
				if (IsGhoulType(t))
					continue;
				// Never rebuild a player AS one of our dialogue NPCs. They derive
				// from a playable survivor, so if one ever leaks back into
				// ListAvailableCharacters() this function would hand it straight
				// back and EnforceRace() would turn the player into a merchant.
				if (IsNpcType(t))
					continue;
				bool m = g_Game.IsKindOf(t, "SurvivorMale_Base");
				if (m == male)
					return t;
			}
		}
		if (male)
			return "SurvivorM_Mirek";
		return "SurvivorF_Linda";
	}
}
