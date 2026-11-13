// Server half of the Fallout skill books (PNV: PNV_Books.c + ActionReadSkillBook).
// Adds skillBookPoints (XpSkillSystem_V001.json, default 3 = Fallout: New Vegas) to the raw
// skill named by the book, capped at 100, then consumes the book.
modded class PNV_SkillBookHandler
{
	override void ReadServer(PlayerBase player, PNV_Gear_Book_Base book)
	{
		if (!GetGame().IsServer() || !player || !book)
			return;

		if (book.PNV_IsPerkBook())
		{
			if (PnvPlayerDataServer.GetInstance().GrantPerk(player, book.PNV_GetPerk()))
				book.Delete();
			return;
		}
		if (!book.PNV_IsSkillBook())
			return;

		PnvServerConfigModel cfg = PnvServerConfig.GetConfig();
		if (!cfg.skillBooksEnabled)
			return;

		int points = cfg.skillBookPoints;
		if (PNV_PerkAccess.Get().Has(player, "Comprehension"))
			points++;
		if (PnvPlayerDataServer.GetInstance().AddSkillFromBook(player, book.PNV_GetSkill(), points))
			book.Delete();
	}
};
