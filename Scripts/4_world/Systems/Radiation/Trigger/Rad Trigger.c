class RadTrigger extends Trigger
{
    protected string			m_TriggerName;
	protected bool				m_Cleanable;
	protected bool				m_WholeOrScaled;
	protected int				m_Clothes;
	protected int			    m_Countdown = 0;
	protected float			    m_Percentage = 0;
	protected float			    m_RadQTy = 0;
	protected float			    m_Radius = 0;
	protected vector			m_Center = "0 0 0";
	RadClothConfig configCLOTH	  = GetDayZGame().GetNYRadClothConfig();
	ref array<string> listaVestitiProtezioni = new array<string>;
	ref array<float> listaValoreProtezioni	 = new array<float>;
	float		protectionH;
	string		listCloth;

	// mSv a worn gas-mask filter absorbs before radiation leaks through (FilterProtection.json);
	// -1 when the filter class is not listed, in which case the mask protects as a plain mask
	float FilterCoverage(ItemBase filter)
	{
		if (!filter)
			return -1;

		FilterProtectionConfig cfg = GetDayZGame().GetNYFilterConfig();
		if (!cfg)
			return -1;

		for (int i = 0; i < cfg.FilterAll.Count(); i++)
		{
			FilterProtectionStat stat = cfg.FilterAll.Get(i);
			if (stat && stat.filterName != "" && filter.IsKindOf(stat.filterName))
				return stat.mSvProtection;
		}

		return -1;
	}

	// SET NAME
		void SetTriggerName(string name)
		{
			m_TriggerName = name;
		}

		string GetTriggerName()
		{
			return m_TriggerName;
		}
	//-------------//

	// GET CENTER
		void SetCenter(vector name)
		{
			m_Center = name;
		}

		vector GetCenterTrigger()
		{
			return m_Center;
		}
	//-------------//

	// GET RADIUS
		void SetRadius(float name)
		{
			m_Radius = name;
		}

		float GetRadiusTrigger()
		{
			return m_Radius;
		}
	//-------------//

 	//  SET CLEANABLE
		void SetCleanable(bool state)
		{
			m_Cleanable = state;
		}

		bool GetCleanable()
		{
			return m_Cleanable;
		}
	//-------------//

	//  SET SetWholeOrScaled
		void SetWholeOrScaled(bool state)
		{
			m_WholeOrScaled = state;
		}

		bool GetWholeOrScaled()
		{
			return m_WholeOrScaled;
		}
	//-------------//

	//  SET %%%
		void SetPercentageApplied(float state)
		{
			m_Percentage = state;
		}

		float GetPercentageApplied()
		{
			return m_Percentage;
		}
	//-------------//
 
	//  SET RAD QTY
		void SetRadiationQty(float state)
		{
			m_RadQTy = state;
		}

		float GetRadiationQty()
		{
			return m_RadQTy;
		}
	//-------------//
	


	// IF NOT a PLAYER fuck off
    override bool CanAddObjectAsInsider(Object object)
    {
        PlayerBase player = PlayerBase.Cast(object);
        return player != null;
    }
};