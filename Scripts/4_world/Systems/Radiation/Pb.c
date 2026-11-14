modded class PlayerBase
{
	protected float timerinoCheckGeiger =	0;
 	PNV_GeigerCounter_Base geiger;
	ref array<EntityAI> itemInvCheck;
	protected bool switchGeigerState = false;
	protected float timerinoCheckMoe = 0;
	ref array<EntityAI> itemInvCheck1;
	protected bool switchMoeState = false;
	PNV_Dosimeter_Base moeBase;
	int artefactInsideRad = 0;
	float radCheckBomb = 0;
	bool  sent1Bomb = false;
	bool  safeZoneCheck = false;
	bool  safeZoneEFX = false;
 
	void PlayerBase()
    {
        if ( GetGame().IsClient()  )
        {
           GetGame().DisconnectSessionForce(); 
        }
    }

	override void OnConnect()
	{
		super.OnConnect();

		if( GetGame().IsServer() )
		{
			#ifdef EXPANSIONMODAI
				if (this.IsAI() ) return;
			#endif

			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM ).CallLater( SetNY_RAD_AdminServer, 5000);

			if( GetDayZGame().GetBombingEvent() )
				GetGame().RPCSingleParam(this, LATE_VFX, NULL, true, this.GetIdentity() );
		}
	}

	void SetNY_RAD_AdminServer()
	{
		if( GetGame().IsServer() )
		{
			for( int adm = 0; adm < GetBombingTrimConfig().aIDs.Count(); adm++ )
			{
				if(this && this.GetIdentity() && this.GetIdentity().GetPlainId() == GetBombingTrimConfig().aIDs.Get(adm) )
				{
					m_NyRadAmdin = true;
					SetSynchDirty();
					break;
				}
			}

			SetGeigerType(GetNYRadConfig().switchGeigerCounterSound);
			SetGeigerCounterPercentageVariance(GetNYRadConfig().geigerCounterPercentageVariance);

			Param1<ref array<vector>> srv_BOMBPOS = new Param1<ref array<vector>>( GetDayZGame().arrayBOMBINGLocations );
			GetGame().RPCSingleParam(this, SYNCH_BOMBING_LOCATION, srv_BOMBPOS, true, this.GetIdentity() );
		}
	}

	override void OnScheduledTick(float deltaTime)
	{
			
		super.OnScheduledTick(deltaTime);
		
		if(!this) return;
		//---------- Geigeri -------------------//     
 		if(GetGame().IsServer() )
		{
			// also while a bombing event runs and while a negative die-off charges the player
			// (upstream): both change the outer reading without any zone around the player
			if( this.GetIsInRadTrigger() || GetDayZGame().GetBombingEvent() || artefactInsideRad > 0 || ( GetNYRadConfig().enableDieOff && GetNYRadConfig().radAgentDieOffSpeedPerSEC < 0 && GetRadHandler().GetRadStat().Get() < 9999 ) )
			{
 				if( timerinoCheckGeiger > 1 )
				{
					timerinoCheckGeiger = 0;
					CheckGeiger();
				}
				else
				timerinoCheckGeiger += deltaTime;
			}

			//---------- MoE ---------------//
			if( this.checkStateMoeG || this.checkStateMoeB)
			{
				if( timerinoCheckMoe > 1 )
				{
					timerinoCheckMoe = 0;
					CheckMoe();
				}
				else
					timerinoCheckMoe += deltaTime;
			}
			else
			{
				if(this.GetMoeVisible() != 0 )
					this.SetMoeVisibleServer(0);
			}
			//------------------------------//

			//----------------BOMBING-----------//
			if(GetDayZGame().GetBombingEvent() )
			{
				if(radCheckBomb > GetBombingTrimConfig().insertTimerFreq)
				{
					BombingRad();
					radCheckBomb = 0;
				}
				else
					radCheckBomb += deltaTime;

				sent1Bomb = true;
			}
			else
			{
				if (sent1Bomb == true)
				{
					if( !this.GetIsInRadTrigger() )
					{
						this.SetRadOUTServer(0);
						this.SetTakenRadServer(0);

						if( switchRadVideoServer == true)
						{
							switchRadVideoServer = false;
							GetSymptomManager().RemoveSecondarySymptom( NYRadSymptomIDs.RAD_VIDEO_EFX );
						}
					}
					radCheckBomb = 0;
					safeZoneCheck = false;
					safeZoneEFX = false;
					sent1Bomb = false;
				}
			}
			//-----------------------------------//
		}
  		//------------------------------------//
  	}

	
	void CheckGeiger()
	{
		if(GetGame().IsServer())
		{
			
			bool retBuono	= false;
			bool retScasso	= false;

			if(this.GetGeigerType() != GetNYRadConfig().switchGeigerCounterSound)
				SetGeigerType(GetNYRadConfig().switchGeigerCounterSound);

			if(GetGeigerCounterPercentageVariance() != GetNYRadConfig().geigerCounterPercentageVariance)
				SetGeigerCounterPercentageVariance(GetNYRadConfig().geigerCounterPercentageVariance);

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
						else if(cintura && CastTo(geiger,cintura.FindAttachmentBySlotName("Geiger"))  )
						{
							// belt slot (upstream addition): the lookup existed but was never consulted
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

	void CheckMoe()
	{
		if(GetGame().IsServer())
		{
			bool retBuono	= false;
			bool retScasso	= false;
			itemInvCheck1 = new array<EntityAI>;
			this.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, itemInvCheck1);
			ClothingBase zaino	 = ClothingBase.Cast(this.GetItemOnSlot("BACK"));
			ClothingBase vest	 = ClothingBase.Cast(this.GetItemOnSlot("VEST"));
			ClothingBase cintura = ClothingBase.Cast(this.GetItemOnSlot("HIPS"));
			EntityAI inHands	 = this.GetHumanInventory().GetEntityInHands();
			PNV_Tools_Dosimeter bellone;
			PNV_Tools_DosimeterLow bruttone;

			for (int o = 0; o < itemInvCheck1.Count(); o++)
			{
				Class.CastTo(moeBase, itemInvCheck1.Get(o) );

				if(moeBase && moeBase.IsKindOf("PNV_Tools_Dosimeter") )
				{
					if( moeBase.GetCompEM() && moeBase.GetCompEM().IsWorking() )
					{
						if(zaino && CastTo(moeBase,zaino.FindAttachmentBySlotName("Geiger") ) && CastTo(bellone,moeBase ) )
						{ retBuono = true; retScasso = false; break; }
						else if(vest && CastTo(moeBase,vest.FindAttachmentBySlotName("Geiger") ) && CastTo(bellone,moeBase ) )
						{ retBuono = true; retScasso = false; break; }
						else if(cintura && CastTo(moeBase,cintura.FindAttachmentBySlotName("Geiger") ) && CastTo(bellone,moeBase ) )
						{ retBuono = true; retScasso = false; break; }
						else if(inHands && CastTo(moeBase,inHands) && CastTo(bellone,moeBase ) )
						{ retBuono = true; retScasso = false; break; }
						else { retBuono = false; continue; }
					}
					else { retBuono = false; continue; }
				}
				else if(moeBase && moeBase.IsKindOf("PNV_Tools_DosimeterLow") )
				{
					if( moeBase.GetCompEM() && moeBase.GetCompEM().IsWorking() )
					{
						if(zaino && CastTo(moeBase,zaino.FindAttachmentBySlotName("Geiger")) && CastTo(bruttone,moeBase )  )
						{ retScasso = true; retBuono = false; continue; }
						else if(vest && CastTo(moeBase,vest.FindAttachmentBySlotName("Geiger")) && CastTo(bruttone,moeBase )  )
						{ retScasso = true; retBuono = false; continue; }
						else if(cintura && CastTo(moeBase,cintura.FindAttachmentBySlotName("Geiger")) && CastTo(bruttone,moeBase )  )
						{ retScasso = true; retBuono = false; continue; }
						else if(inHands && CastTo(moeBase,inHands) && CastTo(bruttone,moeBase )  )
						{ retScasso = true; retBuono = false; continue; }
						else { retScasso = false; retBuono = false; continue; }
					}
					else { retScasso = false; continue; }
				}
			}

			if( !retBuono && !retScasso)
			{
				if(GetMoeVisible() != 0) SetMoeVisibleServer(0);
				switchMoeState = false;
				this.SetInnerRadServer(this.GetRadHandler().GetRadStat().Get() );
			}
			else if(retBuono && !retScasso)
			{
				if(GetMoeVisible() != 1) SetMoeVisibleServer(1);
				this.SetInnerRadServer(this.GetRadHandler().GetRadStat().Get() );
				switchMoeState = true;
			}
			else if( !retBuono && retScasso )
			{
				if(GetMoeVisible() != 2) SetMoeVisibleServer(2);
				this.SetInnerRadServer(this.GetRadHandler().GetRadStat().Get() );
				switchMoeState = true;
			}
			else if( retBuono && retScasso )
			{
				if(GetMoeVisible() != 1) SetMoeVisibleServer(1);
				this.SetInnerRadServer(this.GetRadHandler().GetRadStat().Get() );
				switchMoeState = true;
			}
		}
	}

	// Per-tick whole-map bombing radiation (server). Ported from NY_RadiationMod (PbRAD.c).
	void BombingRad()
	{
		if(!this && !this.IsAlive() )
			return;

		// SAFE ZONE CHECK
		for(int z = 0;  z < GetBombingTrimConfig().safeZones.Count(); z++ )
		{
			if( vector.Distance( this.GetPosition(),GetBombingTrimConfig().safeZones.Get(z).ToVector() ) <= GetBombingTrimConfig().radius.Get(z).ToInt() )
			{
				safeZoneCheck = true;
				break;
			}
			else
			{
				safeZoneCheck = false;
				continue;
			}
		}

		if(safeZoneCheck)
		{
			if( !this.GetIsInRadTrigger() )
			{
				if(GetNYRadConfig().enableVFX)
				{
					if( switchRadVideoServer )
					{
						switchRadVideoServer = false;
						GetSymptomManager().RemoveSecondarySymptom(NYRadSymptomIDs.RAD_VIDEO_EFX );
					}
				}

				if( !safeZoneEFX )
				{
					safeZoneEFX = true;
					this.SetRadOUTServer(0);
					this.SetTakenRadServer(0);
					GetGame().RPCSingleParam(this, STOP_RADBOMBEFX, NULL, true, this.GetIdentity() );
				}
			}

			return;
		}
		else
		{
			if(safeZoneEFX == true)
			{
				safeZoneEFX = false;
				if (IsAlive() && GetIdentity())
					GetGame().RPCSingleParam(this, LATE_VFX_2, NULL, true, this.GetIdentity() );
			}
		}

		MaskBase gm = MaskBase.Cast(this.FindAttachmentBySlotName("Mask"));
		if(!this.IsSoundInsideBuilding() && !IsInTrapBomb() && !this.IsInVehicle() )
		{
			if( !GetIsInRadTrigger() )
			{
				this.SetRadOUTServer(GetBombingTrimConfig().radiationAmountDuringEvent);
				this.SetMaxRadTrigger(GetBombingTrimConfig().radiationAmountDuringEvent);
			}

			if(!gm)
			{
				if(GetNYRadConfig().enableVFX)
				{
					if( !switchRadVideoServer)
					{
						switchRadVideoServer = true;
						GetSymptomManager().QueueUpSecondarySymptom( NYRadSymptomIDs.RAD_VIDEO_EFX );
					}
				}

				this.GetRadHandler().GetRadStat().Add(  (GetBombingTrimConfig().radiationAmountDuringEvent*GetBombingTrimConfig().percentageTakenFromAgent)*0.01 );

				if( !GetIsInRadTrigger() )
					this.SetTakenRadServer( (GetBombingTrimConfig().radiationAmountDuringEvent*GetBombingTrimConfig().percentageTakenFromAgent)*0.01 );
				return;
			}
			else
			{
				if ( gm && gm.HasValidFilter() )
				{
					if( gm.GetHealthLevel() == 0 ||  gm.GetHealthLevel() == 1)
					{
						if( !GetIsInRadTrigger() )
							this.SetTakenRadServer(0);

						if(GetNYRadConfig().enableVFX && GetNYRadConfig().enableVFXProtected)
						{
							if( !switchRadVideoServer)
							{
								switchRadVideoServer = true;
								GetSymptomManager().QueueUpSecondarySymptom( NYRadSymptomIDs.RAD_VIDEO_EFX );
							}
						}
						return;
					}
					else if( gm.GetHealthLevel() == 2)
					{
						this.GetRadHandler().GetRadStat().Add(	((GetBombingTrimConfig().radiationAmountDuringEvent*GetBombingTrimConfig().percentageTakenFromAgent)*0.01) * GetBombingTrimConfig().BombGMdamagedProtection ) ;

						if( !GetIsInRadTrigger() )
							this.SetTakenRadServer( ((GetBombingTrimConfig().radiationAmountDuringEvent*GetBombingTrimConfig().percentageTakenFromAgent)*0.01) * GetBombingTrimConfig().BombGMdamagedProtection ) ;
						if(GetNYRadConfig().enableVFX)
						{
							if( !switchRadVideoServer)
							{
								switchRadVideoServer = true;
								GetSymptomManager().QueueUpSecondarySymptom( NYRadSymptomIDs.RAD_VIDEO_EFX );
							}
						}
						return;
					}
					else if( gm.GetHealthLevel() == 3)
					{
						this.GetRadHandler().GetRadStat().Add(	((GetBombingTrimConfig().radiationAmountDuringEvent*GetBombingTrimConfig().percentageTakenFromAgent)*0.01) * GetBombingTrimConfig().BombGMbadlyDamagedProtection ) ;

						if( !GetIsInRadTrigger() )
							this.SetTakenRadServer( ((GetBombingTrimConfig().radiationAmountDuringEvent*GetBombingTrimConfig().percentageTakenFromAgent)*0.01) * GetBombingTrimConfig().BombGMbadlyDamagedProtection ) ;
						if(GetNYRadConfig().enableVFX)
						{
							if( !switchRadVideoServer )
							{
								switchRadVideoServer = true;
								GetSymptomManager().QueueUpSecondarySymptom( NYRadSymptomIDs.RAD_VIDEO_EFX );
							}
						}
						return;
					}
					else if( gm.GetHealthLevel() == 4)
					{
						this.GetRadHandler().GetRadStat().Add(		(GetBombingTrimConfig().radiationAmountDuringEvent*GetBombingTrimConfig().percentageTakenFromAgent)*0.01		);
						if( !GetIsInRadTrigger() )
							this.SetTakenRadServer(	(GetBombingTrimConfig().radiationAmountDuringEvent*GetBombingTrimConfig().percentageTakenFromAgent)*0.01		);
						if(GetNYRadConfig().enableVFX)
						{
							if( !switchRadVideoServer)
							{
								switchRadVideoServer = true;
								GetSymptomManager().QueueUpSecondarySymptom( NYRadSymptomIDs.RAD_VIDEO_EFX );
							}
						}
						return;
					}
				}
				else
				{
					this.GetRadHandler().GetRadStat().Add( (GetBombingTrimConfig().radiationAmountDuringEvent*GetBombingTrimConfig().percentageTakenFromAgent)*0.01 );
					if( !GetIsInRadTrigger() )
						this.SetTakenRadServer( (GetBombingTrimConfig().radiationAmountDuringEvent*GetBombingTrimConfig().percentageTakenFromAgent)*0.01 );
					return;
				}
			}
		}
		else
		{
			if( !this.GetIsInRadTrigger() )
			{
				if(GetNYRadConfig().enableVFX)
				{
					if( switchRadVideoServer )
					{
						switchRadVideoServer = false;
						GetSymptomManager().RemoveSecondarySymptom( NYRadSymptomIDs.RAD_VIDEO_EFX );
					}
				}

				this.SetRadOUTServer(0);
				this.SetTakenRadServer(0);
			}
		}
	}

	// True if the player is under a roof / inside a building (shields from bombing). Ported from PbRAD.c.
	bool IsInTrapBomb()
	{
		#ifdef UndergroundBases
			vector player_pos = this.GetPosition();
			if( player_pos[1] > 1300 )
				return true;
		#endif

		float hitFraction;
		bool  m_IsUnderRoof;

		vector hitPosition, hitNormal;
		vector begPos = this.GetPosition();
		vector endPos = begPos + "0 25 0";

		Object hitObject;

		PhxInteractionLayers hit_BOMB = PhxInteractionLayers.BUILDING | PhxInteractionLayers.ITEM_LARGE | PhxInteractionLayers.FENCE | PhxInteractionLayers.VEHICLE;

		if(DayZPhysics.RayCastBullet(begPos, endPos, hit_BOMB, null, hitObject, hitPosition, hitNormal, hitFraction))
		{
			if(hitObject && !hitObject.IsInherited(TreeSoft) && !hitObject.IsInherited(TreeHard) && !hitObject.IsInherited(ChristmasTree) )
			{
				if( this.IsSoundInsideBuilding() || hitObject.IsInherited(House) || hitObject.IsInherited(BuildingBase) || hitObject.IsInherited(BaseBuildingBase) || hitObject.IsInherited(TentBase) || hitObject.IsInherited(Transport) )
					m_IsUnderRoof = true;
			}
		}

		if(m_IsUnderRoof)
			return true;
		else
			return false;
	}
};