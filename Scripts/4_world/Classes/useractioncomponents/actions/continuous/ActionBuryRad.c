// Server-side body of the bury/clear action. The shared class (constructor, condition) is defined in
// the PNV mod; this modded class adds the cleanup that touches server-only types (RadTrigger,
// RadiationZone, BombTrigger, GetRadBombMap). Runs only on the server, where PNVServer is loaded.
modded class ActionBuryRad: ActionContinuousBase
{
	override void OnFinishProgressServer(ActionData action_data)
	{
		Object targetObject = action_data.m_Target.GetObject();
		PNV_RadOre cumulo = PNV_RadOre.Cast(targetObject);

		if(cumulo)
		{
			// Disable the radiation zone this waste pile marks
			RadTrigger trigg = RadiationZone.GetInstance().RadTriggers.Get(cumulo.GetAssoZone());
			if(trigg)
				trigg.DeleteSafe();

			// Clear that zone's fog particle ring
			if(GetNYRadConfig().enableParticlesRadZones && cumulo.GetAssoZone() >= 0 && cumulo.GetAssoZone() < RadiationZone.GetInstance().ExternalEFXArray.Count())
			{
				ref array<RadExternalParticle> externalvfx = RadiationZone.GetInstance().ExternalEFXArray.Get(cumulo.GetAssoZone());
				if(externalvfx)
				{
					for(int g = 0; g < externalvfx.Count(); g++)
					{
						RadExternalParticle externalEFX = externalvfx.Get(g);
						if(externalEFX)
							externalEFX.DeleteSafe();
					}
				}
			}

			if(GetNYRadConfig().GatherableWaste == false)
				cumulo.DeleteSafe();			// remove the pile entirely
			else
				cumulo.SetAssoZone(-1);			// free it so it can be collected (and will irradiate the carrier)
		}

		// Bomb-zone waste: disable the bomb trigger + its centre/fog particles
		PNV_RadOreBomb cumulobomb = PNV_RadOreBomb.Cast(targetObject);
		if(cumulobomb)
		{
			BombTrigger btrigg = GetRadBombMap.GetInstance().BombTriggers.Get(cumulobomb.GetAssoZone());
			if(btrigg)
				btrigg.DeleteSafe();

			RadExternalParticleCenter centralvfx = GetRadBombMap.GetInstance().CenterEFXArray.Get(cumulobomb.GetAssoZone());
			if(centralvfx)
				centralvfx.DeleteSafe();

			if(GetNYRadConfig().enableParticlesRadZones)
			{
				ref array<RadExternalParticle> externalvfxb = GetRadBombMap.GetInstance().ExternalEFXArray.Get(cumulobomb.GetAssoZone());
				if(externalvfxb)
				{
					for(int d = 0; d < externalvfxb.Count(); d++)
					{
						RadExternalParticle externalEFXb = externalvfxb.Get(d);
						if(externalEFXb)
							externalEFXb.DeleteSafe();
					}
				}
				GetRadBombMap.GetInstance().ExternalEFXArray.Remove(cumulobomb.GetAssoZone());
			}

			GetRadBombMap.GetInstance().BombTriggers.Remove(cumulobomb.GetAssoZone());
			GetRadBombMap.GetInstance().CenterEFXArray.Remove(cumulobomb.GetAssoZone());

			if(GetNYRadConfig().GatherableWaste == false)
				cumulobomb.DeleteSafe();
			else
				cumulobomb.SetAssoZone(-1);
		}

		if(action_data.m_MainItem)
			action_data.m_MainItem.DecreaseHealth( UADamageApplied.DISMANTLE, false );
	}
};
