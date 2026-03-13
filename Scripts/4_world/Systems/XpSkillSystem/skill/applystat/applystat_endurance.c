//Radiaton Resistance
modded class RadTrigger
{
    override float GetResistencePercent(PlayerIdentity playerIdentity)
    {
        PnvServerPlayerData playerData = PnvPlayerDataServer.GetInstance().GetPlayerData(playerIdentity); 
        int resistencePercent = (playerData.special.endurance - 1 )* 4;
        return resistencePercent;
    }
}

//Healing speed
modded class BloodRegenMdfr: ModifierBase
{
	override void OnTick(PlayerBase player, float deltaT)
	{
		PlayerIdentity playerIdentity = player.GetIdentity();
		int endurance = PnvPlayerDataServer.GetInstance().GetPlayerData(playerIdentity).special.endurance;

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
			int endurance = PnvPlayerDataServer.GetInstance().GetPlayerData(playerIdentity).special.endurance;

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
    float m_EnduranceHealthPool = -1.0;
    float m_LastDamageTime;
    bool m_PoolFullNotified;

    override void EOnFrame(IEntity other, float timeSlice)
    {
        super.EOnFrame(other, timeSlice);

        if (!GetIdentity())
            return;

        float endurance = PnvPlayerDataServer.GetInstance().GetPlayerData(GetIdentity()).special.endurance;
        endurance = Math.Clamp(endurance, 0.0, 10.0);

        float maxPool = endurance * 20.0;

        if (m_EnduranceHealthPool < 0.0)
        {
            m_EnduranceHealthPool = maxPool;
            m_PoolFullNotified = true;
            return;
        }

        if (m_EnduranceHealthPool > maxPool)
        {
            m_EnduranceHealthPool = maxPool;
        }

        float currentTime = GetGame().GetTime();
        float regenDelayMs = 60000.0;
        float regenRatePerSecond = 5.0;

        if (currentTime - m_LastDamageTime < regenDelayMs)
            return;

        if (m_EnduranceHealthPool >= maxPool)
            return;

        m_EnduranceHealthPool = Math.Min(m_EnduranceHealthPool + regenRatePerSecond * timeSlice, maxPool);

        if (m_EnduranceHealthPool >= maxPool && !m_PoolFullNotified)
        {
            ScriptRPC rpc = new ScriptRPC();
            rpc.Write("Endurance health pool fully regenerated!");
            rpc.Send(this, 900050, true, GetIdentity());
            m_PoolFullNotified = true;
        }
    }

    override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
    {
        if (!super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef))
            return false;

        float incomingDamage = damageResult.GetDamage("GlobalHealth", "Health");

        if (incomingDamage <= 0.0)
            return false;

        m_LastDamageTime = GetGame().GetTime();
        m_PoolFullNotified = false;

        float remainingDamage = incomingDamage;
        float absorbedDamage = 0.0;

        bool poolWasActive = m_EnduranceHealthPool > 0.0;

        if (m_EnduranceHealthPool > 0.0)
        {
            if (remainingDamage <= m_EnduranceHealthPool)
            {
                absorbedDamage = remainingDamage;
                m_EnduranceHealthPool = m_EnduranceHealthPool - remainingDamage;
                remainingDamage = 0.0;
            }
            else
            {
                absorbedDamage = m_EnduranceHealthPool;
                remainingDamage = remainingDamage - m_EnduranceHealthPool;
                m_EnduranceHealthPool = 0.0;
            }
        }

        if (remainingDamage > 0.0)
        {
            AddHealth("", "Health", -remainingDamage);
        }

        if (poolWasActive && m_EnduranceHealthPool <= 0.0)
        {
            ScriptRPC rpc = new ScriptRPC();
            rpc.Write("Endurance health pool depleted!");
            rpc.Send(this, 900050, true, GetIdentity());
        }

        return false;
    }
};