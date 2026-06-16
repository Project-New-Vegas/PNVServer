// Radio integration for bombing alarms: while a working radio (TransmitterBase) is in the player's
// inventory, they can receive the radio-gated bombing warning (ALLARME_BOMBING). Without this, the
// default alarm path (enableAdviceOnlyToPersonalRadio = true) never reaches anyone, because nothing
// would set isAbleToReceiveBombingMessage. Ported from NY_RadiationMod (perso.c).

modded class TransmitterBase
{
	bool checkBombRadio;

	void TransmitterBase()
	{
		if(GetGame().IsServer())
		{
			checkBombRadio = false;
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(EffettoRadio, 1000, true);
		}
	}

	void EffettoRadio()
	{
		if(GetGame().IsServer())
		{
			if(!this) return;

			PlayerBase pippone = PlayerBase.Cast( this.GetHierarchyRoot() );

			if( pippone && !pippone.IsAlive() )
				return;

			if( !pippone )
				return;

			Print("[RADIO] EffettoRadio tick: hasEM=" + (this.GetCompEM() != null) + " working=" + (this.GetCompEM() && this.GetCompEM().IsWorking()));	// TEMP debug
			if( this.GetCompEM() && this.GetCompEM().IsWorking() )
			{
				if(!checkBombRadio)
				{
					checkBombRadio = true;
					pippone.SetAbleToReceiveBombingMessageServer(true);
					Print("[RADIO] working radio detected -> bombing advice ENABLED for player");	// TEMP debug
				}
			}
			else
			{
				if(checkBombRadio)
				{
					checkBombRadio = false;
					pippone.SetAbleToReceiveBombingMessageServer(false);
				}
			}
		}
	}

	override void OnInventoryExit(Man player)
	{
		PlayerBase owner = PlayerBase.Cast(player);
		if(owner && checkBombRadio)
		{
			checkBombRadio = false;
			owner.SetAbleToReceiveBombingMessageServer(false);
		}

		super.OnInventoryExit(player);
	}
};
