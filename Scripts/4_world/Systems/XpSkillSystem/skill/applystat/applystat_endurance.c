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

        int resistencePercent = (playerData.Sp(PnvPerks.END) - 1 ) * 4;
        if (playerData.perks.Has("RadResistance"))
            resistencePercent += 25;
        return resistencePercent;
    }
}

// the Pip-Boy RAD page shows the same Endurance + perk resistance
modded class PNV_PipboyServerHooks
{
    // location discovery XP (PNV_Locations)
    override void AddXP(PlayerBase player, int amount)
    {
        if (player && amount > 0)
            PnvPlayerDataServer.GetInstance().AddXP(player, amount);
    }

    override int RadResistPercent(PlayerBase player)
    {
        if (!player || !player.GetIdentity())
            return 0;
        PnvServerPlayerData playerData = PnvPlayerDataServer.GetInstance().GetPlayerData(player.GetIdentity());
        if (!playerData)
            return 0;
        int resistencePercent = (playerData.Sp(PnvPerks.END) - 1) * 4;
        if (playerData.perks.Has("RadResistance"))
            resistencePercent += 25;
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
		int endurance = data.Sp(PnvPerks.END);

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
			int endurance = data.Sp(PnvPerks.END);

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
// every firearm or melee hit costs 100 / (100 + 20 x Endurance) of its health
// damage, which is 120 effective HP at Endurance 1 and 300 at Endurance 10.
// Blood and shock are not scaled (Endurance is hit points in Fallout).
//
// 2026-10-02: the hit is no longer refused and re-applied. The previous
// version returned false from EEOnDamageCalculated and called
// ProcessDirectDamage from inside it; vanilla never does either, and in game
// the nested call never reached the player: creature hits damaged the worn
// clothing (the refused hit still transfers to attachments) while the player's
// health did not move. Now every hit lands normally - clothing armour, wear,
// bleeding and shock exactly as vanilla - and EEHitBy hands back the Endurance
// share of the health it took, using the same TotalDamageResult reads vanilla
// uses in PlayerBase.EEHitBy.
//
// Lethal hits: a hit that would kill only because the bonus was not applied
// yet is refused in EEOnDamageCalculated and its reduced health damage is
// applied directly instead, so Endurance still saves the player from it (that
// one hit then skips its blood/shock/bleeding, like any refused hit).
//
// Only FIRE_ARM and CLOSE_COMBAT are scaled. Server owners can switch the
// whole system off with enduranceExtraHealthEnabled in XpSkillSystem_V001.json.
modded class PlayerBase
{
    // multiplier < 1 when the hit qualifies for the Endurance bonus, else 1
    protected float PNV_EnduranceMultiplier(int damageType)
    {
        if (!GetGame().IsServer())
            return 1.0;
        if (damageType != DamageType.FIRE_ARM && damageType != DamageType.CLOSE_COMBAT)
            return 1.0;
        if (!PnvServerConfig.GetConfig().enduranceExtraHealthEnabled)
            return 1.0;
        PnvServerPlayerData data = PnvPlayerDataServer.GetInstance().GetPlayerData(GetIdentity());
        if (!data)
            return 1.0;
        float endurance = Math.Clamp(data.Sp(PnvPerks.END), 1, 10);
        return 100.0 / (100.0 + endurance * 20.0);
    }

    override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
    {
        float mult = PNV_EnduranceMultiplier(damageType);
        if (mult < 0.999 && damageResult && IsAlive())
        {
            float full = damageResult.GetDamage("", "Health");
            float health = GetHealth("", "Health");
            if (full >= health && full * mult < health)
            {
                // lethal only without the bonus: refuse it and land the reduced damage
                AddHealth("", "Health", -full * mult);
                if (dmgZone != "")
                    AddHealth(dmgZone, "Health", -damageResult.GetDamage(dmgZone, "Health") * mult);
                return false;
            }
        }
        return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
    }

    override void EEHitBy(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
    {
        super.EEHitBy(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
        float mult = PNV_EnduranceMultiplier(damageType);
        if (mult >= 0.999 || !damageResult || !IsAlive())
            return;
        float keep = 1.0 - mult;
        float globalTaken = damageResult.GetDamage("", "Health");
        if (globalTaken > 0)
            AddHealth("", "Health", globalTaken * keep);
        if (dmgZone != "")
        {
            float zoneTaken = damageResult.GetDamage(dmgZone, "Health");
            if (zoneTaken > 0)
                AddHealth(dmgZone, "Health", zoneTaken * keep);
        }
    }
};
