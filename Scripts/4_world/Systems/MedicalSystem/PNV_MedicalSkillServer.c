//============================================================
// Server half of the medical skill seam (see PNV .../MedicalSystem/PNV_MedicalSkill.c).
//
// Medical modifiers run server-side, so they must read the server's own
// per-player store rather than the client cache. PnvPlayerDataServer keys by
// identity and loads-or-creates, so it is the real source of truth and never
// returns null for a valid identity.
//============================================================
modded class PNV_MedicalSkill
{
	override int GetSurvivalSkill(PlayerBase player)
	{
		PnvServerPlayerData data = PNV_ServerSkillData(player);
		if (!data || !data.skills)
			return 0;

		return data.GetSurvivalSkill();
	}

	override int GetMedicineSkill(PlayerBase player)
	{
		PnvServerPlayerData data = PNV_ServerSkillData(player);
		if (!data || !data.skills)
			return 0;

		return data.GetMedicineSkill();
	}

	protected PnvServerPlayerData PNV_ServerSkillData(PlayerBase player)
	{
		if (!player)
			return null;

		PlayerIdentity identity = player.GetIdentity();
		if (!identity)
			return null;

		return PnvPlayerDataServer.GetInstance().GetPlayerData(identity);
	}
};
