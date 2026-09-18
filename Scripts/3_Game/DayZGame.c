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

	//----FILTERS (FilterProtection.json)---------//
	protected ref FilterProtectionConfig m_NyFilterConfig;

	void SetNYFilterConfig(FilterProtectionConfig config2)
	{
		m_NyFilterConfig = config2;
	}

	FilterProtectionConfig GetNYFilterConfig()
	{
		return m_NyFilterConfig;
	}

	//----WRECKS (WreckRadiation.json)---------//
	protected ref WreckRadiationConfig m_NyWreckConfig;

	void SetNYWreckRadiationConfig(WreckRadiationConfig config3)
	{
		m_NyWreckConfig = config3;
	}

	WreckRadiationConfig GetNYWreckRadiationConfig()
	{
		return m_NyWreckConfig;
	}

	//--------BOMBING (Phase 4)-----------//
	protected ref BombingTriggerConfig m_NyRadConfigBomb;
	bool m_EventoBombing = false;
	ref array<vector> arrayBOMBINGLocations = new array<vector>;

	void SetNYBombingConfig(BombingTriggerConfig config)
	{
		m_NyRadConfigBomb = config;
	}

	BombingTriggerConfig GetNYBombingConfig()
	{
		return m_NyRadConfigBomb;
	}

	void SetBombingEvent(bool state)
	{
		m_EventoBombing = state;
	}

	bool GetBombingEvent()
	{
		return m_EventoBombing;
	}
};