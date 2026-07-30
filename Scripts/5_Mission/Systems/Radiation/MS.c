modded class MissionServer
{
	override void OnInit()
	{
		super.OnInit();

		// Runs in OnInit rather than the constructor so the config files are generated
		// reliably at server start (the mission constructor runs too early for this).
		GetNYRadConfig();
		Print("NY RAD Mod Loaded");
		RadiationTriggerConfig config_RAD;
        RadClothConfig config_CLOTHRAD;

		RadiationConfig555.UpgradeConfig("RadiationZones.json", config_RAD);
        GetDayZGame().SetNYRadiationConfig(config_RAD);

        RadCloth555Config.UpgradeConfig("RadClothProtection.json", config_CLOTHRAD);
        GetDayZGame().SetNYRadClothConfig(config_CLOTHRAD);

		if (GetGame().IsServer())
        {
			RadiationZone.ClearInstance();
			RadiationZone.GetInstance();
 		}
	}
};