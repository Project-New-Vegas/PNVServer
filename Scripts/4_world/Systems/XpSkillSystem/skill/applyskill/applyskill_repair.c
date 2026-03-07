// =============================================================
// Fallout Repair Skill
// =============================================================

modded class PluginRepairing extends PluginBase
{	
	override bool Repair(PlayerBase player, ItemBase repair_kit, Object item, float specialty_weight, string damage_zone = "", bool use_kit_qty = true)
	{	
		switch ( item.GetHealthLevel(damage_zone) ) 
		{
			case GameConstants.STATE_PRISTINE:
				break;
			case GameConstants.STATE_RUINED:
				break;
			default:
				CalculateHealth( player, repair_kit, item, specialty_weight, damage_zone, use_kit_qty );
				break;
		}

		return true;
	}

	override void CalculateHealth(PlayerBase player, ItemBase kit, Object item, float specialty_weight, string damage_zone = "", bool use_kit_qty = true)
	{
		bool kit_has_quantity = kit.HasQuantity();
		float cur_kit_quantity = kit.GetQuantity();
		float kit_repair_cost_per_level = GetKitRepairCost( kit, item );
		float kit_repair_cost_adjusted;
		float new_quantity;
	
		// depletion
		if ( cur_kit_quantity > kit_repair_cost_per_level )
		{
			kit_repair_cost_adjusted = kit_repair_cost_per_level;
			kit_repair_cost_adjusted = Math.Clamp( kit_repair_cost_adjusted, 0, 100 );
			if (use_kit_qty)
			{
				new_quantity = kit.GetQuantity() - kit_repair_cost_adjusted;
				kit.SetQuantity( new_quantity );
			}
		}
		else if (!kit_has_quantity)
		{
			// hammers, screwdrivers etc.
		}
		else
		{
			if (use_kit_qty)
			{
				kit.SetQuantity( 0 );
			}
		}
		
		if (kit.GetQuantity() >= 0 && player)
		{
			PnvServerPlayerData playerData = PnvPlayerDataServer.GetInstance().GetPlayerData(player.GetIdentity());
			if (playerData)
			{
				int repairSkill = playerData.GetRepairSkill();

				// Current health of the item
				float currentHealth = item.GetHealth01(damage_zone,"Health");

				// Skill-based max cap
				float maxCap;
				if (repairSkill < 25)
					maxCap = 0.3;   // Badly Damaged
				else if (repairSkill < 50)
					maxCap = 0.5;   // Damaged
				else if (repairSkill < 75)
					maxCap = 0.7;   // Worn
				else
					maxCap = 1.0;   // Pristine

				// If current health is already below cap, bump it *towards* cap
				if (currentHealth < maxCap)
				{
					// Instead of instantly snapping to cap, raise it one "tier" worth
					// (optional — keeps repairs gradual, like vanilla)
					float repairStep = 0.25; // one tier = ~25%
					float newHealth = Math.Min(currentHealth + repairStep, maxCap);

					item.SetHealth01(damage_zone,"Health", newHealth);
				}
				// If already at or above cap, nothing happens (kit still used up)
			}
		}
	}
	
	override bool CanRepair(ItemBase repair_kit, Object item, string damage_zone = "")
	{
		int state = item.GetHealthLevel(damage_zone);
		
		if (state >= GameConstants.STATE_WORN)
		{
			int repair_kit_type = repair_kit.ConfigGetInt( "repairKitType" );
			
			ref array<int> repairable_with_types = new array<int>;
			item.ConfigGetIntArray( "repairableWithKits", repairable_with_types );	
			
			for ( int i = 0; i < repairable_with_types.Count(); i++ )
			{
				int repairable_with_type = repairable_with_types.Get(i);
				
				if ( IsRepairValid( repair_kit_type, repairable_with_type ) )
				{
					return true;
				}
			}
		}
		return false;
	}
}