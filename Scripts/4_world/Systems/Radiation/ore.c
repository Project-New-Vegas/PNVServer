// Server-side behaviour for the gatherable radioactive waste pile (PNV_RadOre).
// While carried (and not shielded by a containerProtectors item) it irradiates the player.
// Ported from NY_RadiationMod (ore.c); bombing-event references stripped until Phase 4 lands.

modded class PNV_RadOre
{
	bool contaminationCheck = false;

	void PNV_RadOre()
	{
		if(GetGame().IsServer())
		{
			for( int l=0; l < GetNYRadConfig().containerProtectors.Count(); l++)
			{
				handProtectionH = GetNYRadConfig().containerProtectors.Get(l);
				listProtection.Insert(handProtectionH);
			}

			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(Effetto, GetNYRadConfig().WasteTickTime, true);
		}
	}

	void Effetto()
	{
		if(GetGame().IsServer())
		{
			if(!this) return;

			PlayerBase pippone = PlayerBase.Cast( this.GetHierarchyRoot() ); // waste carried anywhere on the player
			ItemBase protectionHand;
			EntityAI in_mano;

			if( pippone && !pippone.IsAlive() )
			{
				if(contaminationCheck == true)
				{
					pippone.artefactInsideRad = 0;
					pippone.SetRadOUTServer(0);
					pippone.SetTakenRadServer(0);
					contaminationCheck = false;
				}

				return;
			}

			if( pippone && pippone.GetInventory().HasEntityInInventory( this ) )
			{
				// Hand protection (waste in hands + protective gloves)
				if(pippone && Class.CastTo( in_mano, pippone.GetHumanInventory().GetEntityInHands() ) )
				{
					if(in_mano == this && Class.CastTo( protectionHand, pippone.FindAttachmentBySlotName("Gloves") )   )
					{
						if(IsAnyProtection(listProtection,protectionHand) )
						{
							if( !pippone.GetIsInRadTrigger() && !GetDayZGame().GetBombingEvent() && contaminationCheck == true)
							{
								contaminationCheck = false;

								if(pippone.artefactInsideRad - 1 == 0)
								{
									pippone.artefactInsideRad = 0;
									pippone.SetRadOUTServer(0);
									pippone.SetTakenRadServer(0);
								}
								else
									pippone.artefactInsideRad -= 1;
							}
							else
							{
								if(contaminationCheck)
								{
									contaminationCheck = false;
									pippone.artefactInsideRad -= 1;
								}
							}

							return;
						}
					}
				}
				//-------------------------------------------------------------------------------------------------//

				// Container protection (waste inside a shielded container)
				if( CheckWasteInside(listProtection) == true )
				{
					if( !pippone.GetIsInRadTrigger() && !GetDayZGame().GetBombingEvent() && contaminationCheck == true)
					{
						contaminationCheck = false;

						if(pippone.artefactInsideRad - 1 == 0)
						{
							pippone.artefactInsideRad = 0;
							pippone.SetRadOUTServer(0);
							pippone.SetTakenRadServer(0);
						}
						else
							pippone.artefactInsideRad -= 1;
					}
					else
					{
						if(contaminationCheck)
						{
							contaminationCheck = false;
							pippone.artefactInsideRad -= 1;
						}
					}

					return;
				}
				//-------------------------------------------------------------------------------------------------//

				// Unshielded -> apply radiation
				if(pippone.GetRadOUT() < GetNYRadConfig().RadInsertByWastePerTick*pippone.artefactInsideRad)
				{
					pippone.SetTakenRadServer(GetNYRadConfig().RadInsertByWastePerTick*pippone.artefactInsideRad);
					pippone.SetRadOUTServer(GetNYRadConfig().RadInsertByWastePerTick*pippone.artefactInsideRad);
				}

				if(!contaminationCheck)
					pippone.artefactInsideRad += 1;

				contaminationCheck = true;
				pippone.GetRadHandler().GetRadStat().Add(GetNYRadConfig().RadInsertByWastePerTick);
			}
		}
	}

	override void OnInventoryExit(Man player)
	{
		super.OnInventoryExit(player);

		PlayerBase owner = PlayerBase.Cast(player);
		if(owner && contaminationCheck == true)
		{
			if( !owner.GetIsInRadTrigger() && !GetDayZGame().GetBombingEvent() )
			{
				if(owner.artefactInsideRad - 1 == 0 )
				{
					owner.SetRadOUTServer(0);
					owner.SetTakenRadServer(0);
					owner.artefactInsideRad = 0;
				}
				else
					owner.artefactInsideRad -= 1;
			}
			else
			{
				owner.artefactInsideRad -= 1;
			}

			contaminationCheck = false;
		}
	}

	bool CheckWasteInside( array<string> stringed )
	{
		bool ret = false;

		if(!this) return false;

		ItemBase clothOrBox = ItemBase.Cast( this.GetHierarchyParent() );
		if(!clothOrBox) return false;

		if( IsAnyProtection(stringed,clothOrBox) == true )
			ret = true;

		return ret;
	}

	bool IsAnyProtection( array<string> stringed, ItemBase listProtectionItem )
	{
		bool ret;
		ref array<string> porco = stringed;
		ItemBase lista = listProtectionItem;

		for( int i = 0; i < porco.Count(); i++ )
		{
			ret = ret || lista.IsKindOf( porco.Get(i) );
		}

		return ret;
	}
};
