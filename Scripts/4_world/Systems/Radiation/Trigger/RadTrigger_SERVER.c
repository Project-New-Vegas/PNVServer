modded class RadTrigger extends Trigger
{
		
		int		protectionH;
		string  listCloth;
		float setProtection = 0;
 		float setProtectionMask = 0;
		float setProtectionBody = 0;
		float setProtectionLegs = 0;
		float setProtectionArm = 0;
		float setProtectionEye = 0;
		float setProtectionFeet = 0;
		float setProtectionGloves = 0;
		float setProtectionHead = 0;
		float setProtectionVest = 0;
		float setProtectionBack = 0;
		// clothes-check timer per insider. Upstream fix: one shared float advanced by every
		// insider's OnStay meant that with N players inside each was checked N times too often.
		ref map<PlayerBase, float> timerinoCheckClothes = new map<PlayerBase, float>;
		float protezione;
		RadiationZone radVestiti;
		float  timerinoDestroyTrigger = 0;

 
		void SetProtection()
		{
			if(GetGame().IsServer() )
			{
				for( int a=0; a < configCLOTH.RadClothAll.Count(); a++)
				{
					listCloth	= configCLOTH.RadClothAll.Get(a).clothName;
					protectionH	= configCLOTH.RadClothAll.Get(a).protection;

					listaVestitiProtezioni.Insert(listCloth);
					listaValoreProtezioni.Insert(protectionH);
				}
			}
		 }

		override void OnEnterServerEvent( TriggerInsider insider )
		{
 			if ( insider )
			{
				PlayerBase playerInsider = PlayerBase.Cast( insider.GetObject() );

				if( playerInsider && !playerInsider.GetIsInRadTrigger() )
				{
					playerInsider.SetIsInRadTriggerServer(true);

					// the radiation cloud around the player (the bombing event's client effect), upstream
					// behaviour for zones and wrecks; creature fields opt out (SetEntryCloud(false))
					// only living, connected players: a body or bot has no identity, and a null recipient broadcasts the cloud to every client
					if(GetNYRadConfig().enableParticlesRadZones && GetEntryCloud() && playerInsider.IsAlive() && playerInsider.GetIdentity())
						GetGame().RPCSingleParam(playerInsider, LATE_VFX_2, NULL, true, playerInsider.GetIdentity() );
				}

				if( playerInsider )
					playerInsider.SetMaxRadTrigger(GetRadiationQty());
 			}	
		}

		override void OnLeaveServerEvent( TriggerInsider insider )
		{
 			if ( insider )
			{
				PlayerBase playerInsider = PlayerBase.Cast( insider.GetObject() );

				if(!playerInsider)
					return;

				timerinoCheckClothes.Remove(playerInsider);

				if(playerInsider.GetIsInRadTrigger() )
					playerInsider.SetIsInRadTriggerServer(false);

				playerInsider.switchRadVideoServer = false;
				playerInsider.GetSymptomManager().RemoveSecondarySymptom( NYRadSymptomIDs.RAD_VIDEO_EFX );

				// during a whole-map bombing event the outer reading belongs to the event (BombingRad
				// refreshes it every tick); zeroing it here would make the Geiger dip on every zone exit
				if( !GetDayZGame().GetBombingEvent() || !GetBombingTrimConfig().AllMapEvent )
				{
					playerInsider.SetRadOUTServer(0);

					if(GetNYRadConfig().enableParticlesRadZones && GetEntryCloud())
						GetGame().RPCSingleParam(playerInsider, STOP_RADBOMBEFX, NULL, true, playerInsider.GetIdentity() );
				}

				playerInsider.SetTakenRadServer(0);

				if(playerInsider.GetGeigerWorking() == true)
					playerInsider.SetGeigerWorkingServer(false);

				if(playerInsider.GetBrokenGeigerWorking() == true)
					playerInsider.SetBrokenGeigerWorkingServer(false);
  			}
		}

		override void OnStayServerEvent(TriggerInsider insider, float deltaTime)
		{
			if ( !insider )
				return;

			PlayerBase playerInsider = PlayerBase.Cast( insider.GetObject() );
			if ( !playerInsider )
				return;

			float elapsed = timerinoCheckClothes.Get(playerInsider) + deltaTime;

			if(elapsed > GetNYRadConfig().radiationTriggerTickTime)
			{
				timerinoCheckClothes.Set(playerInsider, 0);

				if ( insider )
				{
 					if(playerInsider)
					{
						if(CheckProtection(playerInsider) == 100)
						{
							// VFX HANDLER
								if(GetNYRadConfig().enableVFX)
								{
									if(GetNYRadConfig().enableVFXProtected)
									{
										if(playerInsider.switchRadVideoServer == false)
										{
 											playerInsider.switchRadVideoServer = true;
											playerInsider.GetSymptomManager().QueueUpSecondarySymptom( NYRadSymptomIDs.RAD_VIDEO_EFX );  //particle on
										}
									}
									else
									{
									
										if( playerInsider.switchRadVideoServer == true)
										{
											playerInsider.switchRadVideoServer = false;
											playerInsider.GetSymptomManager().RemoveSecondarySymptom( NYRadSymptomIDs.RAD_VIDEO_EFX );  //particle on
										}
									}
								}	
							//----------------------------------------//
						}
						else
						{
							// VFX HANDLER
								if(GetNYRadConfig().enableVFX)
								{
 									if( playerInsider.switchRadVideoServer == false)
									{
										playerInsider.switchRadVideoServer = true;
										playerInsider.GetSymptomManager().QueueUpSecondarySymptom( NYRadSymptomIDs.RAD_VIDEO_EFX );  
 									}
								}
							//--------------------------------------------//
						}
 					}
				}
			}
			else
				timerinoCheckClothes.Set(playerInsider, elapsed);
		}

		// Only living players are tracked as insiders (upstream fix): corpses, animals and
		// vehicles used to be enumerated too and went through the OnStay cast every tick.
		override protected bool CanAddObjectAsInsider(Object object)
		{
			PlayerBase player = PlayerBase.Cast(object);
			if (!player)
				return false;

			return player.IsAlive();
		}

		float CheckProtection(PlayerBase playerInsider)
		{
			 
 			if(!playerInsider.IsAlive() ) return 0;
			
				
			Clothing mask = Clothing.Cast(playerInsider.FindAttachmentBySlotName("Mask"));
			Clothing headgear = Clothing.Cast(playerInsider.FindAttachmentBySlotName("Headgear"));
			Clothing body = Clothing.Cast(playerInsider.FindAttachmentBySlotName("Body"));
			Clothing legs = Clothing.Cast(playerInsider.FindAttachmentBySlotName("Legs"));
			Clothing eyewear = Clothing.Cast(playerInsider.FindAttachmentBySlotName("Eyewear"));
			Clothing feet = Clothing.Cast(playerInsider.FindAttachmentBySlotName("Feet"));
			Clothing gloves = Clothing.Cast(playerInsider.FindAttachmentBySlotName("Gloves"));	
			Clothing vest = Clothing.Cast(playerInsider.FindAttachmentBySlotName("Vest"));
			Clothing back = Clothing.Cast(playerInsider.FindAttachmentBySlotName("Back"));	
			ItemBase filter;

			// Clothes wear follows the radiation actually reaching this spot in a scaled zone, not
			// the zone's peak (upstream fix "Damageclothes proportional to the actual LV").
			float radDmgClothes = GetRadiationQty();
			if(GetWholeOrScaled() == false)
			{
				float dmgDist = vector.Distance(playerInsider.GetPosition(), GetCenterTrigger());
				if(dmgDist > GetRadiusTrigger() )
					dmgDist = GetRadiusTrigger();

				float dmgNormalDist = 1 - ( dmgDist/GetRadiusTrigger() );
				if(dmgNormalDist <= 0)
					dmgNormalDist = 0.001;

				radDmgClothes = GetRadiationQty() * dmgNormalDist;
			}

			if(GetNYRadConfig().GasMaskOnly == true)
			{
					if(!mask)
					{
						setProtectionMask = 0;
					}
					else
					{
						if( IsAnyProtection(mask,listaVestitiProtezioni,listaValoreProtezioni) == true )
						{	
							if( GetNYRadConfig().damageClothes == 2 && mask.GetHealth() > 0)
								mask.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							if( mask.IsGasMask() )
							{
								MaskBase gasMask = MaskBase.Cast(mask);
								
								if ( gasMask.HasValidFilter() )
								{
									setProtectionMask = protezione;
									filter = ItemBase.Cast(gasMask.GetExternalFilter());
								}
								else
								{
									setProtectionMask = 0;
								}
							}
							else
							{
								setProtectionMask = protezione; 
							}
						}
						else
						{	
							if( ( GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && mask.GetHealth() > 0)
								mask.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionMask = protezione;
						}
					}
			}
			else
			{

					if(!mask)
					{
						setProtectionMask = 0;
					}
					else
					{
						if( IsAnyProtection(mask,listaVestitiProtezioni,listaValoreProtezioni) == true )
						{	
							if( GetNYRadConfig().damageClothes == 2 && mask.GetHealth() > 0)
								mask.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							if( mask.IsGasMask() )
							{
								MaskBase gasMask1 = MaskBase.Cast(mask);

								if ( gasMask1.HasValidFilter() )
								{
									setProtectionMask = protezione;
									filter = ItemBase.Cast(gasMask1.GetExternalFilter());
								}
								else
								{
									setProtectionMask = 0;
								}
							}
							else
							{
								setProtectionMask = protezione; 
							}
						}
						else
						{	
							if( ( GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && mask.GetHealth() > 0)
								mask.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionMask = protezione;
						}
					}


					if(!headgear)
					{
						setProtectionHead = 0;
					}
					else
					{
						if( IsAnyProtection(headgear,listaVestitiProtezioni,listaValoreProtezioni) == true )
						{	
							if( GetNYRadConfig().damageClothes == 2 && headgear.GetHealth() > 0)
								headgear.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);


							setProtectionHead = protezione; 
						}
						else
						{
							if( (GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && headgear.GetHealth() > 0)
								headgear.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionHead = protezione;
						}
					}
					
					if(!body)
					{
						setProtectionBody = 0;
					}
					else
					{
						if( IsAnyProtection(body,listaVestitiProtezioni,listaValoreProtezioni) == true )
						{	
							if( GetNYRadConfig().damageClothes == 2 && body.GetHealth() > 0)
								body.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionBody = protezione; 
						}
						else
						{
							if( (GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && body.GetHealth() > 0)
								body.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionBody = protezione;
						}
					}

					if(!legs)
					{
						setProtectionLegs = 0;
					}
					else
					{
						if( IsAnyProtection(legs,listaVestitiProtezioni,listaValoreProtezioni) == true )
						{	
							if( GetNYRadConfig().damageClothes == 2  && legs.GetHealth() > 0)
								legs.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionLegs = protezione; 
						}
						else
						{
							if( (GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && legs.GetHealth() > 0)
								legs.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionLegs = protezione;
						}
					}
												 
					if(!eyewear)
					{
						setProtectionEye = 0;
					}
					else
					{
						if( IsAnyProtection(eyewear,listaVestitiProtezioni,listaValoreProtezioni) == true )
						{	
							if( GetNYRadConfig().damageClothes == 2  && eyewear.GetHealth() > 0)
								eyewear.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionEye = protezione; 
						}
						else
						{
							if( (GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && eyewear.GetHealth() > 0)
								eyewear.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionEye = protezione;
						}
					}

					if(!feet)
					{
						setProtectionFeet = 0;
					}
					else
					{
						if( IsAnyProtection(feet,listaVestitiProtezioni,listaValoreProtezioni) == true )
						{	
							if( GetNYRadConfig().damageClothes == 2  && feet.GetHealth() > 0)
								feet.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionFeet = protezione; 
						}
						else
						{
							if( ( GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && feet.GetHealth() > 0)
								feet.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionFeet = protezione;
						}
					}	
					

					if(!gloves)
					{
						setProtectionGloves = 0;
					}
					else
					{
						if( IsAnyProtection(gloves,listaVestitiProtezioni,listaValoreProtezioni) == true )
						{	
							if( GetNYRadConfig().damageClothes == 2 && gloves.GetHealth() > 0)
								gloves.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionGloves = protezione; 
						}
						else
						{
							if( (GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && gloves.GetHealth() > 0)
								gloves.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionGloves = protezione;
						}
					}				
				
					if(!vest)
					{
						setProtectionVest = 0;
					}
					else
					{
						if( IsAnyProtection(vest,listaVestitiProtezioni,listaValoreProtezioni) == true )
						{	
							if( GetNYRadConfig().damageClothes == 2 && vest.GetHealth() > 0)
								vest.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionVest = protezione; 
						}
						else
						{
							if( (GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && vest.GetHealth() > 0)
								vest.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionVest = protezione;
						}
					}									 		

					if(!back)
					{
						setProtectionBack = 0;
					}
					else
					{
						if( IsAnyProtection(back,listaVestitiProtezioni,listaValoreProtezioni) == true )
						{	
							if( GetNYRadConfig().damageClothes == 2 && back.GetHealth() > 0)
								back.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionBack = protezione; 
						}
						else
						{
							if( (GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && back.GetHealth() > 0)
								back.AddHealth("","Health",-( radDmgClothes * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionBack = protezione;
						}
					}		
			}


			//------------------------------------------CALC DAMAGE----------------------------------------------------------------------------------------------------------------//

			float radQuantity;
			float normalDist;
			float normalizedFilter;

 			float dist = vector.Distance(playerInsider.GetPosition(), GetCenterTrigger());
			if(dist > GetRadiusTrigger() )
					dist = GetRadiusTrigger();


 			normalDist = 1 - ( dist/GetRadiusTrigger() ); //normalDist = 1 - ( Math.Pow(dist/GetRadiusTrigger(),2) );

			if(normalDist == 0)
				normalDist += 0.001;

			//------------------- FILTER BASED PROTECTION ---------------------------//
			// A filter absorbs up to its FilterProtection.json capacity; what the zone puts out above
			// that leaks through and lowers the mask's protection by 1 % per 100 mSv of excess.
			float filterCoverage = FilterCoverage(filter);
			if(filter && filterCoverage >= 0)
			{
				float filterLoad = GetRadiationQty();
				if(GetWholeOrScaled() == false)
					filterLoad = GetRadiationQty() * normalDist;

				if(filterLoad > filterCoverage)
				{
					normalizedFilter = (filterLoad - filterCoverage)/100;
					setProtectionMask = setProtectionMask - normalizedFilter;
				}
			}
			//-----------------------------------------------------------------------//


			setProtection = setProtectionBody + setProtectionEye + setProtectionFeet + setProtectionGloves + setProtectionHead + setProtectionLegs + setProtectionMask + setProtectionBack + setProtectionVest;		

 
			if(setProtection >= 100)
				setProtection = 100;
 
			
			//APPLICA RAD
			if(GetWholeOrScaled() == true)
			{
				radQuantity = ((GetRadiationQty() * GetPercentageApplied())/100)*(1-(setProtection/100));
				
				playerInsider.SetRadOUTServer( GetRadiationQty() ); // show external rads
			}
			else
			{
				radQuantity = (((GetRadiationQty() * GetPercentageApplied())/100)*(1-(setProtection/100)))*normalDist; 

				//Calc RADOUT			
 				playerInsider.SetRadOUTServer(   GetRadiationQty()*normalDist  );
			}

			radQuantity = radQuantity * (1- GetResistencePercent(playerInsider.GetIdentity()) / 100.0);
				
			if(playerInsider.GetModifiersManager().IsModifierActive( NYRAD_eModifiers.MDF_NY_SHIELDRAD ) )
				radQuantity = radQuantity * (1 - GetNYRadConfig().ShieldRadiationProtection/100   );
				
			
			playerInsider.GetRadHandler().GetRadStat().Add( radQuantity );
			//----------------------------------------------------------------------------------------------------------------------------------------------------//

			playerInsider.SetTakenRadServer(radQuantity);

			return setProtection;
		}

		float GetResistencePercent(PlayerIdentity playerIdentity)
		{
			return 0;
		};


		//--------CHECH PROTECTION------------//
		bool IsAnyProtection(Clothing vestito, array<string> listaVestitiProtezioni, array<float> listaValoreProtezioni)
		{
			bool ret;
			for( int i = 0; i < listaVestitiProtezioni.Count(); i++ )
			{
				ret = ret || vestito.IsKindOf(listaVestitiProtezioni.Get(i));

				if(ret == true)
				{
					if(vestito.GetHealthLevel() == 0 )
					{
						protezione = listaValoreProtezioni.Get(i);
					}
					else if( vestito.GetHealthLevel() == 1)
					{
						protezione = listaValoreProtezioni.Get(i) * GetNYRadConfig().wornProtection/100;
					}
					else if( vestito.GetHealthLevel() == 2)
					{
						protezione = listaValoreProtezioni.Get(i) * GetNYRadConfig().damagedProtection/100;
					}
					else if( vestito.GetHealthLevel() == 3)
					{
						protezione = listaValoreProtezioni.Get(i) * GetNYRadConfig().badlyDamagedProtection/100;
					}
					else if( vestito.GetHealthLevel() == 4)
					{
						protezione = 0;
					}

					break;
				}
				else
				{
					protezione = 0;
					continue;
				}
			}

			return ret;
		}
	//---------------------------------------//
};

// the Pip-Boy RAD page: the same clothing rule as CheckProtection, without its side effects
modded class PNV_PipboyServerHooks
{
	override float ClothingProtection(PlayerBase player)
	{
		RadClothConfig cfg = GetDayZGame().GetNYRadClothConfig();
		if (!cfg || !cfg.RadClothAll)
			return 0;
		array<string> slots = new array<string>;
		slots.Insert("Mask");
		if (!GetNYRadConfig().GasMaskOnly)
		{
			slots.Insert("Headgear");
			slots.Insert("Body");
			slots.Insert("Legs");
			slots.Insert("Eyewear");
			slots.Insert("Feet");
			slots.Insert("Gloves");
			slots.Insert("Vest");
			slots.Insert("Back");
		}
		float total = 0;
		foreach (string slot : slots)
		{
			Clothing c = Clothing.Cast(player.FindAttachmentBySlotName(slot));
			if (!c)
				continue;
			if (slot == "Mask" && c.IsGasMask())
			{
				MaskBase gas = MaskBase.Cast(c);
				if (gas && !gas.HasValidFilter())
					continue;
			}
			total += ItemProtection(c, cfg);
		}
		return Math.Min(total, 100);
	}

	protected float ItemProtection(Clothing c, RadClothConfig cfg)
	{
		for (int i = 0; i < cfg.RadClothAll.Count(); i++)
		{
			if (!c.IsKindOf(cfg.RadClothAll.Get(i).clothName))
				continue;
			float p = cfg.RadClothAll.Get(i).protection;
			switch (c.GetHealthLevel())
			{
				case 0: return p;
				case 1: return p * GetNYRadConfig().wornProtection / 100;
				case 2: return p * GetNYRadConfig().damagedProtection / 100;
				case 3: return p * GetNYRadConfig().badlyDamagedProtection / 100;
			}
			return 0;
		}
		return 0;
	}

}
