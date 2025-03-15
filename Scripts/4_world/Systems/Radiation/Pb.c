modded class PlayerBase
{
	protected float timerinoCheckGeiger =	0;
 	PNV_GeigerCounter_Base geiger;
	ref array<EntityAI> itemInvCheck;
	protected bool switchGeigerState = false;
 
	void PlayerBase()
    {
        if ( GetGame().IsClient()  )
        {
           GetGame().DisconnectSessionForce(); 
        }
    }

	override void OnScheduledTick(float deltaTime)
	{
			
		super.OnScheduledTick(deltaTime);
		
		if(!this) return;
		//---------- Geigeri -------------------//     
 		if(GetGame().IsServer() )
		{
			if( this.GetIsInRadTrigger() )
			{	
 				if( timerinoCheckGeiger > 1 )
				{
					timerinoCheckGeiger = 0;
					CheckGeiger();
				}
				else
				timerinoCheckGeiger += deltaTime;
			}
		}
  		//------------------------------------//
  	}

	
	void CheckGeiger()
	{
		if(GetGame().IsServer())
		{
			
			bool retBuono	= false;
			bool retScasso	= false;

			itemInvCheck = new array<EntityAI>;
			this.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, itemInvCheck);
				
			for (int o = 0; o < itemInvCheck.Count(); o++)
			{
				Class.CastTo(geiger, itemInvCheck.Get(o) );
				if(geiger && geiger.GetCompEM() && geiger.GetCompEM().IsWorking() )
 				{
					if (geiger.IsKindOf("PNV_Tools_Geiger")  )	
					{
						ClothingBase zaino	 = ClothingBase.Cast(this.GetItemOnSlot("BACK"));
						ClothingBase vest	 = ClothingBase.Cast(this.GetItemOnSlot("VEST"));
						ClothingBase cintura = ClothingBase.Cast(this.GetItemOnSlot("HIPS"));
						EntityAI inHands	 = this.GetHumanInventory().GetEntityInHands();


						if(zaino && CastTo(geiger,zaino.FindAttachmentBySlotName("Geiger"))  )
						{
							//GetGame().ChatPlayer("BEL GEIGER NELLO SLOT ZAINO");
							retBuono = true;
 							break;
						}
						else if(vest &&  CastTo(geiger,vest.FindAttachmentBySlotName("Geiger"))  )
						{	
							//GetGame().ChatPlayer("BEL GEIGER NELLO SLOT CINTURA");
							retBuono = true;
 							break;
						}
						else if(inHands && CastTo(geiger,inHands  ))
						{
							//GetGame().ChatPlayer("BEL GEIGER IN MANO");
							retBuono = true;
 							break;
						}
						else
						{
							//GetGame().ChatPlayer("BEL GEIGER DENTRO CARGO");
							retScasso = true;
 							continue;
						}
						//retBuono = true;
						//GetGame().ChatPlayer("Trovato BUONO FUNZIONANTE");
						//break;
					}
					else if (geiger.IsKindOf("PNV_Tools_GeigerBroken")     )	
					{
						//GetGame().ChatPlayer("Trovato ROTTO FUNZIONANTE");
						retScasso = true;
  						continue;
					}
				}
			}


			if( !retBuono && !retScasso)
			{
				if(this.GetGeigerWorking() == true)
					this.SetGeigerWorkingServer(false);

				if(this.GetBrokenGeigerWorking() == true)
					this.SetBrokenGeigerWorkingServer(false);

				switchGeigerState = false;

				//GetGame().ChatPlayer("NESSUN GEIGER FUNZIONANTE");
			}
			else if(retBuono && !retScasso)
			{
				
				if(this.GetGeigerWorking() == false)
					this.SetGeigerWorkingServer(true);

				if(this.GetBrokenGeigerWorking() == true)
					this.SetBrokenGeigerWorkingServer(false);

				switchGeigerState = true;

				//GetGame().ChatPlayer("GEIGER BUONO | DA SOLO");
			}
			else if( !retBuono && retScasso )
			{
				if(this.GetGeigerWorking() == true)
					this.SetGeigerWorkingServer(false);

				if(this.GetBrokenGeigerWorking() == false)
					this.SetBrokenGeigerWorkingServer(true);

				switchGeigerState = true;

				//GetGame().ChatPlayer("GEIGER SCASSSO | DA SOLO");
			}
			else if( retBuono && retScasso )
			{
				if(this.GetGeigerWorking() == false)
					this.SetGeigerWorkingServer(true);

				if(this.GetBrokenGeigerWorking() == true)
					this.SetBrokenGeigerWorkingServer(false);

				switchGeigerState = true;

				//GetGame().ChatPlayer("GEIGER ENTRAMBI | MA BUONO");
			}
		}
  	}
};