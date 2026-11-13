modded class StaminaHandler
{
	/**
	 * This player's Strength, from the SERVER's own per-player store.
	 *
	 * PnvPlayerDataServer keys by identity and loads-or-creates, so it is the
	 * real source of truth here. The client-side cache must never be read on
	 * the server: it is a single-slot store fed by an RPC only clients receive,
	 * so it is always null server-side and dereferencing it throws every frame.
	 */
	protected int PNV_ServerStrength()
	{
		if (!m_Player)
			return 0;

		PlayerIdentity identity = m_Player.GetIdentity();
		if (!identity)
			return 0;

		PnvServerPlayerData data = PnvPlayerDataServer.GetInstance().GetPlayerData(identity);
		if (!data || !data.special)
			return 0;

		return data.Sp(PnvPerks.STR);
	}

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
			pnv_str = PNV_ServerStrength();

		// --- Load penalty scaling ---
		float loadPenaltyFactor = 1.0 - pnv_str * 0.0667;
		loadPenaltyFactor = Math.Clamp(loadPenaltyFactor, 0.333, 1.0);
		if (PNV_PerkAccess.Get().Has(m_Player, "StrongBack"))
			loadPenaltyFactor *= 0.75;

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
			pnv_str = PNV_ServerStrength();

		// Reduce drain slightly with strength
		float multiplier = 1.0 - (pnv_str * 0.03); // tweakable
		return Math.Clamp(multiplier, 0.7, 1.0);
	}
}