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
//
// Fallout's Endurance hit-point bonus. A player's maximum health cannot be
// changed at runtime, so the bonus is expressed as incoming-damage scaling:
// every firearm or melee hit is multiplied by 100 / (100 + 20 x Endurance),
// which is 120 effective HP at Endurance 1 and 300 at Endurance 10.
//
// A TotalDamageResult cannot be edited from script, so the engine's hit is
// refused (returning false means "do not apply this damage") and the same ammo
// is re-applied to the same zone through ProcessDirectDamage at the reduced
// coefficient. That re-applied hit is an ordinary hit: clothing armour,
// bleeding, shock and the EEHitBy chain run on it exactly once.
//
// Only FIRE_ARM and CLOSE_COMBAT are scaled. Explosions carry a distance
// fall-off and CUSTOM damage (falls, burning, vehicle hits, geysers) carries
// its own damageCoef; neither survives a re-application with a plain
// multiplier, so those pass through unchanged.
//
// 2026-09-23: the previous version passed the reduced damage AMOUNT, negated,
// as the damageCoef argument, which is a multiplier. It cancelled the real hit
// and asked the engine for "ammo damage x -45", a heal or a no-op, and its
// guard flag was only cleared when that re-application called back, so the
// NEXT real hit sometimes went through at full, unscaled damage. Players saw
// blood splatter with no damage on one shot and full damage on another.
// Server owners can switch the whole system off with enduranceExtraHealthEnabled
// in XpSkillSystem_V001.json.
modded class PlayerBase
{
    // true only while the re-applied ProcessDirectDamage call below is running
    protected bool m_PNV_ReapplyingEnduranceDamage;

    override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
    {
        if (!GetGame().IsServer() || m_PNV_ReapplyingEnduranceDamage)
            return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);

        if (damageType != DamageType.FIRE_ARM && damageType != DamageType.CLOSE_COMBAT)
            return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);

        if (!PnvServerConfig.GetConfig().enduranceExtraHealthEnabled)
            return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);

        PnvServerPlayerData data = PnvPlayerDataServer.GetInstance().GetPlayerData(GetIdentity());
        if (!data)
            return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);

        float endurance = Math.Clamp(data.special.endurance, 1, 10);
        float damageMultiplier = 100.0 / (100.0 + endurance * 20.0);
        if (damageMultiplier >= 0.999)
            return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);

        // Refuse the engine's hit and land the same ammo on the same zone at the
        // reduced coefficient. ProcessDirectDamage is synchronous, so the guard is
        // cleared right after it returns and can never stick to the next hit.
        m_PNV_ReapplyingEnduranceDamage = true;
        ProcessDirectDamage(damageType, source, dmgZone, ammo, modelPos, damageMultiplier);
        m_PNV_ReapplyingEnduranceDamage = false;
        return false;
    }
};
