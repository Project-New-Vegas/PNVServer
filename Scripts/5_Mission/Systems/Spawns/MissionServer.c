// Kicks off the JSON static spawns (Spawns/npcs.json, Spawns/crates.json) once the
// mission has started. The short delay lets the central economy finish restoring
// persisted objects first, so PNV_SpawnManager's "already there" check sees them and
// a persistent crate is never doubled.

modded class MissionServer
{
	override void OnMissionStart()
	{
		super.OnMissionStart();
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(PNV_RunStaticSpawns, 3000, false);
	}

	void PNV_RunStaticSpawns()
	{
		PNV_SpawnManager.SpawnAll();
	}
}
