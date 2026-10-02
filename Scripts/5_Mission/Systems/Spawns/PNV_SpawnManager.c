//============================================================
// PNV static spawns  (server)
//
// Admins place dialogue / trade NPCs and lockable loot crates by coordinates in two
// JSON files under the server profile. Both are (re)created on every server start:
//
//   $profile:ProjectNewVegas/Spawns/npcs.json
//   {
//       "npcs": [
//           { "className": "PNV_NPC_Ringo", "placeOnSurface": 1, "position": [ 3702.5, 0, 5992.1 ],
//             "yaw": 180, "comment": "Prospector Saloon", "enabled": 1 }
//       ]
//   }
//
//   placeOnSurface is per row: 1 = ignore the stored Y and stand on the terrain (the usual
//   case); 0 = use the Y exactly, for an upper floor or a roof (a Y of 0 still snaps).
//   Optional per NPC row: "gear": ["PNV_Uniforms_...", "GP5GasMask"] is created in the
//   NPC's inventory (clothing to its slot, other items into whatever it wears) and
//   "hands": "PNV_Weapons_..." is put in its hands. Crate rows may add "pitch" and
//   "roll" (degrees) next to "yaw" to tilt a crate on a slope.
//   {
//       ]
//   }
//
//   $profile:ProjectNewVegas/Spawns/crates.json
//   {
//       "persistent": 0,              // 0 = fresh, locked, empty crate every restart
//                                     // 1 = the CE saves the crate (lock state + loot) and
//                                     //     the spawner skips it while it still exists
//       "crates": [
//           { "className": "PNV_Containers_MillitaryCrate", "placeOnSurface": 1, "position": [ 3710, 0, 5990 ],
//             "yaw": 90, "comment": "behind the bar", "enabled": 1 }
//       ]
//   }
//
// Every entry is checked before it spawns: the class has to exist in CfgVehicles,
// an NPC is expected to carry a PNVDialogue block (otherwise it has no Talk action and
// - if it derives from a survivor - the playable-list filter does not protect it),
// a crate is expected to derive from LockableContainer_Base. Anything already standing
// at the spot with the same class is left alone, so re-running the spawner (or a CE
// restore of a persistent crate) never doubles up.
//
// The same two files are edited by PNV Dialogue Forge (Spawns tabs), which knows the
// NPC and crate classes from the mod and validates coordinates before saving.
//============================================================

static const string PNV_SPAWNS_FOLDER      = "$profile:ProjectNewVegas/Spawns";
static const string PNV_NPC_SPAWNS_FILE    = "$profile:ProjectNewVegas/Spawns/npcs.json";
static const string PNV_CRATE_SPAWNS_FILE  = "$profile:ProjectNewVegas/Spawns/crates.json";

class PNV_SpawnPointJson
{
	string className = "";
	int placeOnSurface = 1;                         // 1 = stand on the terrain (y ignored); 0 = use y as given
	ref array<float> position = new array<float>;   // [x, y, z]; y <= 0 always snaps to the ground
	float yaw = 0;
	string comment = "";
	int enabled = 1;
	float pitch = 0;                                // crates on slopes; characters stay upright
	float roll = 0;
	ref array<string> gear = new array<string>;     // NPCs: item classes created in the inventory
	string hands = "";                              // NPCs: item class held in the hands
	ref array<ref array<float>> route = new array<ref array<float>>;   // travelling merchants: waypoints [x, y, z]
	string routeMode = "loop";                      // "loop" | "pingpong" | "random"
}

class PNV_NpcSpawnsJson
{
	ref array<ref PNV_SpawnPointJson> npcs = new array<ref PNV_SpawnPointJson>;
}

class PNV_CrateSpawnsJson
{
	int persistent = 0;
	ref array<ref PNV_SpawnPointJson> crates = new array<ref PNV_SpawnPointJson>;
}

class PNV_SpawnManager
{
	static const float DEDUPE_RADIUS = 0.5;

	// ------------------------------------------------------------ entry point

	static void SpawnAll()
	{
		if (!GetGame() || !GetGame().IsServer())
			return;

		EnsureFolder();

		int npcs = SpawnNpcs();
		int crates = SpawnCrates();
		Print("[PNV_Spawns] done: " + npcs.ToString() + " NPC(s), " + crates.ToString() + " crate(s) placed");
	}

	// ------------------------------------------------------------ files

	protected static void EnsureFolder()
	{
		if (!FileExist("$profile:ProjectNewVegas"))
			MakeDirectory("$profile:ProjectNewVegas");
		if (!FileExist(PNV_SPAWNS_FOLDER))
			MakeDirectory(PNV_SPAWNS_FOLDER);
	}

	protected static PNV_NpcSpawnsJson LoadNpcFile()
	{
		PNV_NpcSpawnsJson data = new PNV_NpcSpawnsJson();
		string err;
		if (!FileExist(PNV_NPC_SPAWNS_FILE))
		{
			// A disabled example so admins see the shape of an entry.
			PNV_SpawnPointJson example = new PNV_SpawnPointJson();
			example.className = "PNV_NPC_Ringo";
			example.position.Insert(0);
			example.position.Insert(0);
			example.position.Insert(0);
			example.comment = "Example - set the position, then enabled = 1";
			example.enabled = 0;
			data.npcs.Insert(example);
			if (!JsonFileLoader<PNV_NpcSpawnsJson>.SaveFile(PNV_NPC_SPAWNS_FILE, data, err))
				Print("[PNV_Spawns] could not write default npcs.json -> " + err);
			return data;
		}
		if (!JsonFileLoader<PNV_NpcSpawnsJson>.LoadFile(PNV_NPC_SPAWNS_FILE, data, err))
		{
			Print("[PNV_Spawns] npcs.json parse error -> " + err);
			return null;
		}
		return data;
	}

	protected static PNV_CrateSpawnsJson LoadCrateFile()
	{
		PNV_CrateSpawnsJson data = new PNV_CrateSpawnsJson();
		string err;
		if (!FileExist(PNV_CRATE_SPAWNS_FILE))
		{
			PNV_SpawnPointJson example = new PNV_SpawnPointJson();
			example.className = "PNV_Containers_MillitaryCrate";
			example.position.Insert(0);
			example.position.Insert(0);
			example.position.Insert(0);
			example.comment = "Example - set the position, then enabled = 1";
			example.enabled = 0;
			data.crates.Insert(example);
			if (!JsonFileLoader<PNV_CrateSpawnsJson>.SaveFile(PNV_CRATE_SPAWNS_FILE, data, err))
				Print("[PNV_Spawns] could not write default crates.json -> " + err);
			return data;
		}
		if (!JsonFileLoader<PNV_CrateSpawnsJson>.LoadFile(PNV_CRATE_SPAWNS_FILE, data, err))
		{
			Print("[PNV_Spawns] crates.json parse error -> " + err);
			return null;
		}
		return data;
	}

	// ------------------------------------------------------------ spawning

	protected static int SpawnNpcs()
	{
		PNV_NpcSpawnsJson data = LoadNpcFile();
		if (!data || !data.npcs)
			return 0;

		int placed = 0;
		for (int i = 0; i < data.npcs.Count(); i++)
		{
			PNV_SpawnPointJson p = data.npcs.Get(i);
			if (!p || p.enabled == 0)
				continue;

			string label = "npcs.json #" + (i + 1).ToString() + " (" + p.className + ")";
			if (!ClassExists(p.className, label))
				continue;

			if (!GetGame().ConfigIsExisting("CfgVehicles " + p.className + " PNVDialogue"))
				Print("[PNV_Spawns] WARNING " + label + ": no PNVDialogue block - it will have no Talk action, and if it derives from a survivor the playable-list filter does not cover it.");

			Object npc = SpawnOne(p, false, label);
			if (npc)
			{
				placed++;
				ApplyGear(npc, p, label);
				ApplyRoute(npc, p, label);
			}
		}
		return placed;
	}

	protected static int SpawnCrates()
	{
		PNV_CrateSpawnsJson data = LoadCrateFile();
		if (!data || !data.crates)
			return 0;

		bool persistent = data.persistent != 0;
		int placed = 0;
		for (int i = 0; i < data.crates.Count(); i++)
		{
			PNV_SpawnPointJson p = data.crates.Get(i);
			if (!p || p.enabled == 0)
				continue;

			string label = "crates.json #" + (i + 1).ToString() + " (" + p.className + ")";
			if (!ClassExists(p.className, label))
				continue;

			if (!GetGame().IsKindOf(p.className, "LockableContainer_Base"))
				Print("[PNV_Spawns] WARNING " + label + ": not a LockableContainer_Base - it will spawn, but it is not a lockable crate.");

			if (SpawnOne(p, persistent, label))
				placed++;
		}
		return placed;
	}

	protected static bool ClassExists(string className, string label)
	{
		if (className == "")
		{
			Print("[PNV_Spawns] SKIP " + label + ": empty className");
			return false;
		}
		if (!GetGame().ConfigIsExisting("CfgVehicles " + className))
		{
			Print("[PNV_Spawns] SKIP " + label + ": class is not in CfgVehicles (typo, or the mod PBO does not contain it)");
			return false;
		}
		return true;
	}

	/**
	 * Place one entry. Returns the new object, or null when the entry was skipped
	 * (bad position, or something of that class already stands there).
	 */
	protected static Object SpawnOne(PNV_SpawnPointJson p, bool persistent, string label)
	{
		if (!p.position || p.position.Count() != 3)
		{
			Print("[PNV_Spawns] SKIP " + label + ": position must be [x, y, z]");
			return null;
		}

		vector pos = Vector(p.position.Get(0), p.position.Get(1), p.position.Get(2));
		if (pos[0] == 0 && pos[2] == 0)
		{
			Print("[PNV_Spawns] SKIP " + label + ": position is still 0 0 0");
			return null;
		}
		// Per row: placeOnSurface = 1 stands the object on the terrain; 0 keeps the typed height
		// (upper floors, roofs). A height of 0 or below always means "on the ground".
		if (p.placeOnSurface != 0 || pos[1] <= 0)
			pos[1] = GetGame().SurfaceY(pos[0], pos[2]);

		if (AlreadyThere(p.className, pos))
		{
			Print("[PNV_Spawns] keep " + label + ": already present at " + pos.ToString());
			return null;
		}

		// Same recipe as vanilla's ObjectSpawner: full setup, physics, navmesh update,
		// and - unless the admin asked for persistence - no lifetime and no CE record,
		// so the object simply disappears with the server and is rebuilt next start.
		int flags = ECE_SETUP | ECE_UPDATEPATHGRAPH | ECE_CREATEPHYSICS | ECE_KEEPHEIGHT | ECE_NOLIFETIME | ECE_DYNAMIC_PERSISTENCY;
		if (persistent)
		{
			flags &= ~ECE_DYNAMIC_PERSISTENCY;
			flags &= ~ECE_NOLIFETIME;
		}

		// Infected-type creatures (e.g. neutral or merchant Securitrons) only get their AI agent
		// when asked for at creation; without it they never move or react. Other classes are
		// left exactly as before.
		if (GetGame().IsKindOf(p.className, "DayZInfected"))
			flags |= ECE_INITAI;

		Object obj = GetGame().CreateObjectEx(p.className, pos, flags, RF_IGNORE);
		if (!obj)
		{
			Print("[PNV_Spawns] FAILED " + label + ": CreateObjectEx returned null");
			return null;
		}

		obj.SetPosition(pos);
		obj.SetOrientation(Vector(p.yaw, p.pitch, p.roll));

		string note = "";
		if (p.comment != "")
			note = " - " + p.comment;
		Print("[PNV_Spawns] placed " + label + " at " + pos.ToString() + " yaw " + p.yaw.ToString() + note);
		return obj;
	}

	//! Fill an NPC's inventory from its row: every gear class goes to its clothing slot or
	//! into the cargo of what it already wears; `hands` ends up held. Unknown classes are
	//! reported and skipped, so one typo never stops the rest of the outfit.
	//! Hand a travelling merchant its waypoints. Each is [x, y, z] (y is ignored: the merchant
	//! walks on the ground); routeMode picks "loop", "pingpong" or "random". No route = it wanders
	//! around its spawn natively, like vanilla infected.
	protected static void ApplyRoute(Object obj, PNV_SpawnPointJson p, string label)
	{
		if (!p.route || p.route.Count() == 0)
			return;

		PNV_Animals_Securitron_Base merchant = PNV_Animals_Securitron_Base.Cast(obj);
		if (!merchant || !merchant.PNV_IsTraveling())
		{
			Print("[PNV_Spawns] WARNING " + label + ": has a route but is not a travelling merchant (pnvTraveling); the route is ignored.");
			return;
		}

		array<vector> points = new array<vector>;
		for (int i = 0; i < p.route.Count(); i++)
		{
			array<float> waypoint = p.route.Get(i);
			if (!waypoint || waypoint.Count() < 2)
			{
				Print("[PNV_Spawns] WARNING " + label + ": route point " + (i + 1).ToString() + " is not [x, y, z]; skipped.");
				continue;
			}
			float x = waypoint.Get(0);
			float z = waypoint.Get(waypoint.Count() - 1);
			if (x == 0 && z == 0)
			{
				Print("[PNV_Spawns] WARNING " + label + ": route point " + (i + 1).ToString() + " is still 0 0 0; skipped.");
				continue;
			}
			points.Insert(Vector(x, GetGame().SurfaceY(x, z), z));
		}
		if (points.Count() == 0)
			return;

		string mode = p.routeMode;
		if (mode != "loop" && mode != "pingpong" && mode != "random")
		{
			Print("[PNV_Spawns] WARNING " + label + ": routeMode '" + mode + "' is not loop / pingpong / random; using loop.");
			mode = "loop";
		}
		merchant.PNV_SetRoute(points, mode);
		Print("[PNV_Spawns] " + label + ": route of " + points.Count().ToString() + " waypoint(s), " + mode);
	}

	protected static void ApplyGear(Object obj, PNV_SpawnPointJson p, string label)
	{
		EntityAI owner = EntityAI.Cast(obj);
		if (!owner)
			return;
		if (p.gear)
		{
			for (int i = 0; i < p.gear.Count(); i++)
			{
				string cls = p.gear.Get(i);
				if (cls == "")
					continue;
				if (!ItemClassExists(cls))
				{
					Print("[PNV_Spawns] WARNING " + label + ": gear '" + cls + "' is not an item class - skipped");
					continue;
				}
				EntityAI item = owner.GetInventory().CreateInInventory(cls);
				if (!item)
					Print("[PNV_Spawns] WARNING " + label + ": no room for gear '" + cls + "' (wear something with cargo first, or a slot is taken)");
			}
		}
		if (p.hands != "")
		{
			Man man = Man.Cast(obj);
			if (!man)
			{
				Print("[PNV_Spawns] WARNING " + label + ": 'hands' is set but the object is not a character");
				return;
			}
			if (!ItemClassExists(p.hands))
			{
				Print("[PNV_Spawns] WARNING " + label + ": hands '" + p.hands + "' is not an item class - skipped");
				return;
			}
			EntityAI held = man.GetHumanInventory().CreateInHands(p.hands);
			if (!held)
				Print("[PNV_Spawns] WARNING " + label + ": could not put '" + p.hands + "' in hands");
		}
	}

	protected static bool ItemClassExists(string cls)
	{
		if (GetGame().ConfigIsExisting("CfgVehicles " + cls))
			return true;
		if (GetGame().ConfigIsExisting("CfgWeapons " + cls))
			return true;
		return GetGame().ConfigIsExisting("CfgMagazines " + cls);
	}

	//! True when an object of this class already stands within DEDUPE_RADIUS of pos
	//! (a CE-restored persistent crate, or a second run of the spawner).
	protected static bool AlreadyThere(string className, vector pos)
	{
		array<Object> objects = new array<Object>;
		array<CargoBase> cargos = new array<CargoBase>;
		GetGame().GetObjectsAtPosition3D(pos, DEDUPE_RADIUS, objects, cargos);
		for (int i = 0; i < objects.Count(); i++)
		{
			Object o = objects.Get(i);
			if (o && o.GetType() == className)
				return true;
		}
		return false;
	}
}
