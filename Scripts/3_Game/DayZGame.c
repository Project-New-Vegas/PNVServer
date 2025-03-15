modded class DayZGame
{	
	protected ref RadiationTriggerConfig m_NyRadConfig;
    protected ref RadClothConfig m_NyClothConfig;
	
	//--------POLTERJSON-----------//
	
    void SetNYRadiationConfig(RadiationTriggerConfig config)
    {
        m_NyRadConfig = config;
    }

    RadiationTriggerConfig GetNYRadiationConfig()
    {
		return m_NyRadConfig;
    }

    //----CLOTH---------//
    void SetNYRadClothConfig(RadClothConfig config1)
    {
        m_NyClothConfig = config1;
    }

    RadClothConfig GetNYRadClothConfig()
    {
		return m_NyClothConfig;
    }
};