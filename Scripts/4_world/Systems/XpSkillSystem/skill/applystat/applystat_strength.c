modded class StaminaHandler
{
	override float GetStaminaCap()
	{
		if (!m_Player)
			return super.GetStaminaCap();

		float baseMaxStamina = GetStaminaMax();
		float playerLoad = m_Player.GetPlayerLoad();

		// --- Strength ---
		PlayerIdentity identity = m_Player.GetIdentity();
		int pnv_str = 0;

		if (identity)
			pnv_str = PnvPlayerDataServer.GetInstance().GetPlayerData(identity).special.strength;

		// --- Load penalty scaling ---
		float loadPenaltyFactor = 1.0 - pnv_str * 0.0667;
		loadPenaltyFactor = Math.Clamp(loadPenaltyFactor, 0.333, 1.0);

		// --- Vanilla thresholds ---
		const float STAMINA_WEIGHT_LIMIT_THRESHOLD = 6000.0;
		const float STAMINA_MAX_CAP_WEIGHT = 24000.0;

		float loadEffect = 0.0;

		if (playerLoad > STAMINA_WEIGHT_LIMIT_THRESHOLD)
		{
			loadEffect = (playerLoad - STAMINA_WEIGHT_LIMIT_THRESHOLD) / (STAMINA_MAX_CAP_WEIGHT - STAMINA_WEIGHT_LIMIT_THRESHOLD);
		}

		loadEffect = Math.Clamp(loadEffect, 0.0, 1.0);

		// --- Final cap ---
		float staminaCap = baseMaxStamina * (1.0 - loadEffect * loadPenaltyFactor);

		return staminaCap;
	}

	// Optional: reduce stamina drain based on strength
	override float GetDepletionMultiplier()
	{
		if (!m_Player)
			return super.GetDepletionMultiplier();

		PlayerIdentity identity = m_Player.GetIdentity();
		int pnv_str = 0;

		if (identity)
			pnv_str = PnvPlayerDataClient.GetInstance().GetPlayerData().GetSpecialSkill("Strength");

		// Reduce drain slightly with strength
		float multiplier = 1.0 - (pnv_str * 0.03); // tweakable
		return Math.Clamp(multiplier, 0.7, 1.0);
	}
}