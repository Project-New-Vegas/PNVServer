class CfgPatches
{
    class PNVServer
    {
        requiredAddons[] = {};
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