// =============================================================
// Fallout Repair Skill
//
// The Repair skill caps how far a player can restore an item:
//
//     skill < 25  ->  0.30   (Badly Damaged)
//     skill < 50  ->  0.50   (Damaged)
//     skill < 75  ->  0.70   (Worn)
//     skill >= 75 ->  1.00   (Pristine)
//
// Each successful repair moves the item one tier (PNV_REPAIR_STEP) towards
// that cap rather than snapping straight to it.
//
// WHY THE ORDER MATTERS
// The previous version depleted the repair kit FIRST and only then decided
// whether any health could be restored. Three separate paths reached the
// "kit consumed, nothing repaired" outcome reported on the live server:
//
//   1. the item was already at or above the skill cap -- the common case,
//      since a skill-0 player has a 0.30 cap and almost anything worth
//      repairing sits above that;
//   2. PnvPlayerDataServer had no record for the identity yet, so the whole
//      health block was skipped while the kit had already been billed;
//   3. the kit carried no repairKitType, which vanilla treats as "outside
//      regular repair kit logic" and never depletes.
//
// Every decision is now made before anything is consumed. PNV_GetRepairTarget
// returns the health to apply, or a negative value meaning "this repair cannot
// happen", and only a non-negative target ever reaches the kit.
//
// CanRepair is deliberately left skill-agnostic. It is evaluated as part of the
// action condition on the client as well, where PnvPlayerDataServer does not
// exist, so a skill-aware answer here would disagree with the server and make
// the action flicker. The cap is enforced where the data actually lives.
// =============================================================

modded class PluginRepairing extends PluginBase
{
	//! Health01 restored per successful repair, before the skill cap is applied.
	static const float PNV_REPAIR_STEP = 0.25;

	//! Returned by PNV_GetRepairTarget when no repair is possible.
	static const float PNV_NO_REPAIR = -1.0;

	override bool Repair(PlayerBase player, ItemBase repair_kit, Object item, float specialty_weight, string damage_zone = "", bool use_kit_qty = true)
	{
		if (!item)
			return false;

		int healthLevel = item.GetHealthLevel(damage_zone);
		if (healthLevel == GameConstants.STATE_PRISTINE || healthLevel == GameConstants.STATE_RUINED)
			return false;

		if (PNV_GetRepairTarget(player, item, damage_zone) < 0.0)
			return false;

		CalculateHealth(player, repair_kit, item, specialty_weight, damage_zone, use_kit_qty);
		return true;
	}

	/**
	 * Health01 this repair should leave the item at, or PNV_NO_REPAIR when the
	 * repair must not happen at all.
	 *
	 * Reads the server-side skill cache, so this is only meaningful on the
	 * server. A missing record is treated as "cannot repair" rather than
	 * "repair for free": billing a kit against unknown skill data is exactly
	 * the failure this rewrite removes.
	 */
	float PNV_GetRepairTarget(PlayerBase player, Object item, string damage_zone)
	{
		if (!player || !item)
			return PNV_NO_REPAIR;

		PlayerIdentity identity = player.GetIdentity();
		if (!identity)
			return PNV_NO_REPAIR;

		PnvServerPlayerData playerData = PnvPlayerDataServer.GetInstance().GetPlayerData(identity);
		if (!playerData)
		{
			PnvSkillSystemLogger.Log("Repair aborted: no server player data for " + identity.GetId() + ", kit left untouched.");
			return PNV_NO_REPAIR;
		}

		float maxCap = PNV_GetRepairCap(playerData.GetRepairSkill());
		float currentHealth = item.GetHealth01(damage_zone, "Health");

		// Already at or past what this skill level can achieve.
		if (currentHealth >= maxCap)
			return PNV_NO_REPAIR;

		return Math.Min(currentHealth + PNV_REPAIR_STEP, maxCap);
	}

	//! Highest health01 the given Repair skill can restore an item to.
	float PNV_GetRepairCap(int repairSkill)
	{
		if (repairSkill < 25)
			return 0.3;		// Badly Damaged

		if (repairSkill < 50)
			return 0.5;		// Damaged

		if (repairSkill < 75)
			return 0.7;		// Worn

		return 1.0;			// Pristine
	}

	override void CalculateHealth(PlayerBase player, ItemBase kit, Object item, float specialty_weight, string damage_zone = "", bool use_kit_qty = true)
	{
		// Decide first. Nothing below this line runs unless the repair is real.
		float newHealth = PNV_GetRepairTarget(player, item, damage_zone);
		if (newHealth < 0.0)
			return;

		EntityAI entity;
		Class.CastTo(entity, item);

		if (entity)
			entity.SetAllowDamage(true);

		// Kit depletion. Vanilla only bills kits that declare a repairKitType;
		// anything else (the bypass path in CanRepair) is never consumed.
		if (kit && kit.ConfigGetInt("repairKitType"))
		{
			bool kit_has_quantity = kit.HasQuantity();
			float cur_kit_quantity = kit.GetQuantity();
			float kit_repair_cost_per_level = GetKitRepairCost(kit, item);
			float kit_repair_cost_adjusted;
			float new_quantity;

			if (cur_kit_quantity > kit_repair_cost_per_level)
			{
				kit_repair_cost_adjusted = Math.Clamp(kit_repair_cost_per_level, 0, 100);
				if (use_kit_qty)
				{
					new_quantity = cur_kit_quantity - kit_repair_cost_adjusted;
					kit.SetQuantity(new_quantity);
				}
			}
			else if (!kit_has_quantity)
			{
				// Hammers, screwdrivers and other quantity-less tools.
			}
			else
			{
				if (use_kit_qty)
					kit.SetQuantity(0);
			}
		}

		item.SetHealth01(damage_zone, "Health", newHealth);

		if (entity)
			entity.ProcessInvulnerabilityCheck(entity.GetInvulnerabilityTypeString());
	}

	override bool CanRepair(ItemBase repair_kit, Object item, string damage_zone = "")
	{
		if (!repair_kit || !item)
			return false;

		int state = item.GetHealthLevel(damage_zone);

		// STATE_RUINED is 4, i.e. >= STATE_WORN. The previous test let ruined
		// items offer the repair action, which Repair() then always refused.
		if (state == GameConstants.STATE_RUINED || state < GameConstants.STATE_WORN)
			return false;

		int repair_kit_type = repair_kit.ConfigGetInt("repairKitType");

		// Outside regular repair-kit logic (blowtorch and friends). Vanilla lets
		// these through without a repairableWithKits match, and never bills them.
		if (!repair_kit_type)
			return true;

		array<int> repairable_with_types = new array<int>;
		item.ConfigGetIntArray("repairableWithKits", repairable_with_types);

		for (int i = 0; i < repairable_with_types.Count(); i++)
		{
			if (IsRepairValid(repair_kit_type, repairable_with_types.Get(i)))
				return true;
		}

		return false;
	}
}
