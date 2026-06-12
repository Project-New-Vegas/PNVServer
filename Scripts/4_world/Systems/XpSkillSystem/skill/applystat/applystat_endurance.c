//Radiaton Resistance
modded class RadTrigger
{
    override float GetResistencePercent(PlayerIdentity playerIdentity)
    {
        if (!playerIdentity)
            return 0;

        PnvServerPlayerData playerData = PnvPlayerDataServer.GetInstance().GetPlayerData(playerIdentity);
        if (!playerData)
            return 0;

        int resistencePercent = (playerData.special.endurance - 1 ) * 4;
        return resistencePercent;
    }
}

//Healing speed
modded class BloodRegenMdfr: ModifierBase
{
	override void OnTick(PlayerBase player, float deltaT)
	{
		PlayerIdentity playerIdentity = player.GetIdentity();
		PnvServerPlayerData data;
		if (playerIdentity)
			data = PnvPlayerDataServer.GetInstance().GetPlayerData(playerIdentity);
		if (!data)
		{
			// identity/data gone (e.g. mid-disconnect) - fall back to vanilla regen
			super.OnTick(player, deltaT);
			return;
		}
		int endurance = data.special.endurance;

		if(endurance >= 9)
		{
			m_TickIntervalActive = 1.0;
		}
		else if(endurance >= 6 && endurance <= 8)
		{
			m_TickIntervalActive = 2.0;
		}
		else
			m_TickIntervalActive = 3.0;

		float regencoef = 0.0;
		if(endurance >= 9)
		{
			regencoef = 3.5;
		}
		else if(endurance >= 6 && endurance <= 8)
		{
			regencoef = 2.3;
		}
		else
			regencoef = 1.0;

		float regen_modifier_water = GetRegenModifierWater( player.GetStatWater().Get() );
		float regen_modifier_energy = GetRegenModifierEnergy( player.GetStatEnergy().Get() );
		float blood_regen_amount = PlayerConstants.BLOOD_REGEN_RATE_PER_SEC * regen_modifier_water * regen_modifier_energy;

		blood_regen_amount = regencoef * (blood_regen_amount * deltaT); // regencoef - regen coeffecient
		player.AddHealth("","Blood", blood_regen_amount); // Does this need globalHealth?
	}
}
modded class HealthRegenMdfr: ModifierBase
{

	override void OnTick(PlayerBase player, float deltaT)
	{
		if(player.IsAlive())
		{
			PlayerIdentity playerIdentity = player.GetIdentity();
			PnvServerPlayerData data;
			if (playerIdentity)
				data = PnvPlayerDataServer.GetInstance().GetPlayerData(playerIdentity);
			if (!data)
			{
				// identity/data gone (e.g. mid-disconnect) - fall back to vanilla regen
				super.OnTick(player, deltaT);
				return;
			}
			int endurance = data.special.endurance;

			if(endurance >= 9)
			{
				m_TickIntervalActive = 1.0;
			}
			else if(endurance >= 6 && endurance <= 8)
			{
				m_TickIntervalActive = 2.0;
			}
			else
				m_TickIntervalActive = 3.0;

			float regencoef = 0.0;
			if(endurance >= 9)
			{
				regencoef = 3.5;
			}
			else if(endurance >= 6 && endurance <= 8)
			{
				regencoef = 2.3;
			}
			else
				regencoef = 1.0;

			float blood = player.GetHealth("GlobalHealth", "Blood");
			float blood_scale_normalized = Math.InverseLerp(PlayerConstants.BLOOD_THRESHOLD_FATAL, player.GetMaxHealth("", "Blood"), blood);
			blood_scale_normalized = Math.Clamp(blood_scale_normalized,0,1);
			float regen_amount = Math.Lerp(PlayerConstants.HEALTH_REGEN_MIN, PlayerConstants.HEALTH_REGEN_MAX, blood_scale_normalized);
			float bone_regen_amount = regen_amount;

			regen_amount = regencoef * (regen_amount * deltaT); // regencoef - regen coeffecient
			player.AddHealth("GlobalHealth", "Health" , regen_amount);
			
			player.AddHealth("RightArm","Health",bone_regen_amount * PlayerConstants.DAMAGE_ZONE_BLOOD_REGEN_MODIFIER );
			player.AddHealth("RightHand","Health",bone_regen_amount * PlayerConstants.DAMAGE_ZONE_BLOOD_REGEN_MODIFIER);
			player.AddHealth("LeftArm","Health",bone_regen_amount * PlayerConstants.DAMAGE_ZONE_BLOOD_REGEN_MODIFIER);
			player.AddHealth("LeftHand","Health",bone_regen_amount * PlayerConstants.DAMAGE_ZONE_BLOOD_REGEN_MODIFIER);
			
			if ( player.m_BrokenLegState == eBrokenLegs.NO_BROKEN_LEGS )
			{
				//Leg regen when legs are NOT BROKEN
				player.AddHealth("RightLeg","Health", PlayerConstants.LEG_HEALTH_REGEN);
				player.AddHealth("RightFoot","Health", PlayerConstants.LEG_HEALTH_REGEN);
				player.AddHealth("LeftLeg","Health", PlayerConstants.LEG_HEALTH_REGEN);
				player.AddHealth("LeftFoot","Health", PlayerConstants.LEG_HEALTH_REGEN);
			}
			else
			{
				//Leg regen when legs are BROKEN or SPLINTED
				player.AddHealth("RightLeg","Health", PlayerConstants.LEG_HEALTH_REGEN_BROKEN);
				player.AddHealth("RightFoot","Health",PlayerConstants.LEG_HEALTH_REGEN_BROKEN);
				player.AddHealth("LeftLeg","Health", PlayerConstants.LEG_HEALTH_REGEN_BROKEN);
				player.AddHealth("LeftFoot","Health", PlayerConstants.LEG_HEALTH_REGEN_BROKEN);
			}
			
			player.AddHealth("Torso","Health",regen_amount * PlayerConstants.DAMAGE_ZONE_BLOOD_REGEN_MODIFIER);
			player.AddHealth("Head","Health",regen_amount * PlayerConstants.DAMAGE_ZONE_BLOOD_REGEN_MODIFIER);
		}
	}
}

//Extra Health
modded class PlayerBase
{
    bool m_ProcessingReducedDamage;

    override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
    {
        // Server authoritative
        if (!GetGame().IsServer())
        {
            return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
        }

        // Prevent recursive damage scaling
        if (m_ProcessingReducedDamage)
        {
            m_ProcessingReducedDamage = false;

            return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
        }

        if (!super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef))
        {
            return false;
        }

        auto data = PnvPlayerDataServer.GetInstance().GetPlayerData(GetIdentity());
        if (!data)
        {
            return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
        }

        float incomingDamage = damageResult.GetDamage("GlobalHealth", "Health");

        if (incomingDamage <= 0.0)
            return false;

        float endurance = data.special.endurance;
        endurance = Math.Clamp(endurance, 0.0, 10.0);

        // 100 → 300 effective HP scaling
        float effectiveHP = 100.0 + (endurance * 20.0);

        float damageMultiplier = 100.0 / effectiveHP;

        float reducedDamage = incomingDamage * damageMultiplier;

        // No reduction needed
        if (Math.AbsFloat(reducedDamage - incomingDamage) < 0.01)
        {
            return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
        }

        // Re-apply reduced damage once
        m_ProcessingReducedDamage = true;

        ProcessDirectDamage(damageType, source, dmgZone, ammo, modelPos, -reducedDamage);

        return false;
    }
};