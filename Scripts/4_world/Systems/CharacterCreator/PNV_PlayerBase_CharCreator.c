//============================================================
// PNV Character Creator - deferred appearance apply hook (server)
//
// The chosen clothing/beard is applied a short delay after the character
// spawns (so the char is fully initialized - the beard/lifespan quirk needs a
// ready character). CallLater targets a method on the player object, so it must
// live on PlayerBase.
//============================================================
modded class PlayerBase
{
	void PNV_CCApplyDeferred()
	{
		PNV_CharCreatorServer.ApplyPending(this);
	}
}
