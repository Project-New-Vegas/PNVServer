// note: needs to be same as on client
class PnvServerConfigModel
{
    // gain xp
    int xpKillInfected = 60;
    int xpKillAnimal = 50;
    int xpKillPlayer = 500;
    //  AI survivor bots. They are PlayerBase, so without their own value they
    //  silently paid the full xpKillPlayer bounty.
    int xpKillBot = 100;
    //  just for testing
    int xpFireGun = 0;

    // apply skill
    //  unarmed - how many times the dealt damage is applied as extra damage at most (i.e. for skill 100)
    float maxExtraDamageMultiplierUnarmed = 4.0;
    //  melee - how many times the dealt damage is applied as extra damage at most (i.e. for skill 100)
    float maxExtraDamageMultiplierMelee = 5.0;
    //  gun - max recoild and sway reduction (i.e. for skill 100)
    float maxRecoilAndSwayReduction = 0.9;

    // *** new options added by feature request ***
    // if true the server will wipe a player's skill data when they die (resetOnDeath)
    bool resetOnDeathEnabled = true;
    // maximum level a character can reach; 0 means no cap (unlimited)
    int maxCharacterLevel = 0;
    // if true, enables the perception skill system that alerts players to nearby dangers
    bool perceptionEnabled = true;
    // if true, incoming firearm/melee damage is scaled by 100 / (100 + 20 x Endurance)
    // (the Fallout Endurance hit-point bonus). false = vanilla damage for everyone.
    bool enduranceExtraHealthEnabled = true;
    // Fallout skill books: reading one adds skillBookPoints to its raw skill (3 = New Vegas, 1 = Fallout 3)
    bool skillBooksEnabled = true;
    int skillBookPoints = 3;
}

class PnvServerConfig
{
    private static ref PnvServerConfigModel m_Config;

    static PnvServerConfigModel GetConfig()
    {
        if (m_Config == null)
        {
            MakeDirectory(PNV_SERVER_CONFIG_FOLDER);
            LoadOrCreateConfig();
        }
        return m_Config;
    }

    static void SendConfig(PlayerBase player)
    {
        if (!m_Config)
        {
            PnvServerSkillSystemLogger.Log("Server config not found and cannot be sent to player: " + player.GetIdentity().GetId());
            return;
        }
        auto configParams = new Param1<PnvServerConfigModel>(m_Config);
        GetGame().RPCSingleParam(player, PNV_SERVER_XP_SKILL_SYSTEM_CONFIG_TYPE, configParams, true, player.GetIdentity());
        PnvServerSkillSystemLogger.Log("Sent config to player: " + player.GetIdentity().GetId());
    }

    private static void LoadOrCreateConfig()
    {
        if (m_Config)
        {
            PnvServerSkillSystemLogger.Log("A server config already exists and will not be loaded.");
            return;
        }

        string filePath = PNV_SERVER_CONFIG_FOLDER + PNV_SERVER_CONFIG_FILE;
        string error;
        
        // load
        if (FileExist(filePath))
        {
            // Construct BEFORE loading, as vanilla CfgGameplayHandler does. The
            // serializer only overwrites members present in the file, so a key the
            // file predates keeps its class default. Passing a null reference let
            // the serializer build the object itself, and keys missing from an
            // older JSON came back as 0: after xpKillBot was added (2026-09-08),
            // servers still running the previous JSON paid 0 XP for bot kills.
            m_Config = new PnvServerConfigModel();
            if (JsonFileLoader<PnvServerConfigModel>.LoadFile(filePath, m_Config, error))
            {
                PnvServerSkillSystemLogger.Log("Server config loaded.");

                // Write it back so any key added since the file was created shows
                // up in the file with its default, where the admin can see it.
                if (!JsonFileLoader<PnvServerConfigModel>.SaveFile(filePath, m_Config, error))
                {
                    PnvServerSkillSystemLogger.Log("Error re-saving server config: " + error);
                }
                return;
            }

            PnvServerSkillSystemLogger.Log("Error loading server config: " + error);
            m_Config = null;
        }

        // create
        m_Config = new PnvServerConfigModel();
        if (JsonFileLoader<PnvServerConfigModel>.SaveFile(filePath, m_Config, error))
        {
            PnvServerSkillSystemLogger.Log("Persisted new server config.");
        }
        else
        {
            PnvServerSkillSystemLogger.Log("Error saving server config: " + error);
        }
    }
}