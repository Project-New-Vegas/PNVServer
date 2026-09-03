class CfgPatches
{
	class PNVServer
	{
		// PNVServer references 20+ PNV-defined classes (DialogueSourceNPC,
		// PNV_NotPlayerBase, PNV_CharacterCreatorMenu, PNV_CCApply, ...) and now
		// modded-classes PNV_MedicalSkill, so PNV must be loaded first. This was
		// empty and only worked by luck of load order.
		requiredAddons[] = {"PNV_Scripts"};
	};
};

class CfgMods
{
	class PNVServer
	{
		type = "mod";
		dependencies[] = 
		{
			"Game", "World", "Mission"
		};
		class defs
		{
			class gameScriptModule
			{
				value = "";
				files[] = {"PNVServer/Scripts/3_Game"};
			};
			class worldScriptModule
			{
				value = "";
				files[] = {"PNVServer/Scripts/4_World"};
			};
			class missionScriptModule
			{
				value = "";
				files[] = {"PNVServer/Scripts/5_Mission"};
			};
		};
	};
};
