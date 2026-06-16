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
		float timerinoCheckClothes = 0;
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
					playerInsider.SetIsInRadTriggerServer(true);
					playerInsider.SetMaxRadTrigger(GetRadiationQty());				 
 			}	
		}

		override void OnLeaveServerEvent( TriggerInsider insider )
		{
 			if ( insider )
			{
				PlayerBase playerInsider = PlayerBase.Cast( insider.GetObject() );

				if(playerInsider && playerInsider.GetIsInRadTrigger() )
					playerInsider.SetIsInRadTriggerServer(false);					

				playerInsider.switchRadVideoServer = false;
 				playerInsider.GetSymptomManager().RemoveSecondarySymptom( NYRadSymptomIDs.RAD_VIDEO_EFX );   

				playerInsider.SetRadOUTServer(0);

				if(playerInsider.GetGeigerWorking() == true)
					playerInsider.SetGeigerWorkingServer(false);

				if(playerInsider.GetBrokenGeigerWorking() == true)
					playerInsider.SetBrokenGeigerWorkingServer(false);
  			}
		}

		override void OnStayServerEvent(TriggerInsider insider, float deltaTime)
		{
			
			if(timerinoCheckClothes > GetNYRadConfig().radiationTriggerTickTime)
			{
				timerinoCheckClothes = 0;

				if ( insider )
				{
					PlayerBase playerInsider = PlayerBase.Cast( insider.GetObject() );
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
				timerinoCheckClothes += deltaTime;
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
								mask.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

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
								mask.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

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
								mask.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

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
								mask.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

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
								headgear.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);


							setProtectionHead = protezione; 
						}
						else
						{
							if( (GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && headgear.GetHealth() > 0)
								headgear.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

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
								body.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionBody = protezione; 
						}
						else
						{
							if( (GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && body.GetHealth() > 0)
								body.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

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
								legs.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionLegs = protezione; 
						}
						else
						{
							if( (GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && legs.GetHealth() > 0)
								legs.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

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
								eyewear.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionEye = protezione; 
						}
						else
						{
							if( (GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && eyewear.GetHealth() > 0)
								eyewear.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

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
								feet.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionFeet = protezione; 
						}
						else
						{
							if( ( GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && feet.GetHealth() > 0)
								feet.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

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
								gloves.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionGloves = protezione; 
						}
						else
						{
							if( (GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && gloves.GetHealth() > 0)
								gloves.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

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
								vest.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionVest = protezione; 
						}
						else
						{
							if( (GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && vest.GetHealth() > 0)
								vest.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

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
								back.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

							setProtectionBack = protezione; 
						}
						else
						{
							if( (GetNYRadConfig().damageClothes == 2 || GetNYRadConfig().damageClothes == 1 ) && back.GetHealth() > 0)
								back.AddHealth("","Health",-( GetRadiationQty() * GetNYRadConfig().percentageDMGClothes)/100);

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
			if(GetWholeOrScaled() == true)
			{
				if(    filter &&  filter.GetType()  == "PNV_Consumables_GasMaskFilterLow" && GetRadiationQty() > GetNYRadConfig().FilterLow_mSvCoverage  ) 
				{
							normalizedFilter = (GetRadiationQty() - GetNYRadConfig().FilterLow_mSvCoverage)/100  ;
							setProtectionMask = setProtectionMask - normalizedFilter;
				}
				else if ( filter && filter.GetType()  == "PNV_Consumables_GasMaskFilterMed"  && GetRadiationQty() > GetNYRadConfig().FilterMed_mSvCoverage    )
				{
							normalizedFilter = (GetRadiationQty() - GetNYRadConfig().FilterMed_mSvCoverage)/100  ;
							setProtectionMask = setProtectionMask - normalizedFilter;
				}
				else if ( filter && filter.GetType()  == "PNV_Consumables_GasMaskFilterHigh"  && GetRadiationQty() > GetNYRadConfig().FilterMed_mSvCoverage    )
				{
							normalizedFilter = (GetRadiationQty() - GetNYRadConfig().FilterHigh_mSvCoverage)/100  ;
							setProtectionMask = setProtectionMask - normalizedFilter;
				}
			}
			else
			{
				if(filter &&      filter.GetType()  == "PNV_Consumables_GasMaskFilterLow" && GetRadiationQty()*normalDist > GetNYRadConfig().FilterLow_mSvCoverage  ) 
				{
							normalizedFilter = (GetRadiationQty()*normalDist - GetNYRadConfig().FilterLow_mSvCoverage)/100  ;
							setProtectionMask = setProtectionMask - normalizedFilter;
				}
				else if (filter && filter.GetType()  == "PNV_Consumables_GasMaskFilterMed"  && GetRadiationQty()*normalDist > GetNYRadConfig().FilterMed_mSvCoverage    )
				{
							normalizedFilter = (GetRadiationQty()*normalDist - GetNYRadConfig().FilterMed_mSvCoverage)/100  ;
							setProtectionMask = setProtectionMask - normalizedFilter;
				}
				else if (filter && filter.GetType()  == "PNV_Consumables_GasMaskFilterHigh"  && GetRadiationQty()*normalDist > GetNYRadConfig().FilterMed_mSvCoverage    )
				{
							normalizedFilter = (GetRadiationQty()*normalDist - GetNYRadConfig().FilterHigh_mSvCoverage)/100  ;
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