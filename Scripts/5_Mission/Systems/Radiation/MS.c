modded class MissionServer
{
	override void OnInit()
	{
		super.OnInit();

		// Runs in OnInit rather than the constructor so the config files are generated
		// reliably at server start (the mission constructor runs too early for this).
		// FilterProtection.json goes first: when it does not exist yet its defaults are seeded
		// from the filter capacities an older GeneralSetting.json still carries, and the
		// GetNYRadConfig() call right after may rewrite that file without them
		FilterProtectionConfig config_FILTERS;
		FilterProtection555Config.UpgradeConfig("FilterProtection.json", config_FILTERS);
		GetDayZGame().SetNYFilterConfig(config_FILTERS);

		GetNYRadConfig();
		Print("NY RAD Mod Loaded");
		RadiationTriggerConfig config_RAD;
		RadClothConfig config_CLOTHRAD;
		WreckRadiationConfig config_WRECKS;

		RadiationConfig555.UpgradeConfig("RadiationZones.json", config_RAD);
		GetDayZGame().SetNYRadiationConfig(config_RAD);

		RadCloth555Config.UpgradeConfig("RadClothProtection.json", config_CLOTHRAD);
		GetDayZGame().SetNYRadClothConfig(config_CLOTHRAD);

		WreckRadiation555Config.UpgradeConfig("WreckRadiation.json", config_WRECKS);
		GetDayZGame().SetNYWreckRadiationConfig(config_WRECKS);
		PNV_WreckRadiationHook.Get().StartSweep();	// finds the listed map objects (a few cells per frame)

		if (GetGame().IsServer())
        {
			RadiationZone.ClearInstance();
			RadiationZone.GetInstance();
 		}
	}
};