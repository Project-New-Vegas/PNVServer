modded class NY_RadiationMdfr extends ModifierBase
{
	override protected void OnTick(PlayerBase player, float deltaT)
	{
		#ifdef EXPANSIONMODAI
        if(player.IsAI() ) return;
		#endif

		//DIEOFF
		if(GetNYRadConfig().enableDieOff == true)
		{
			if(    (GetNYRadConfig().radAgentDieOffSpeedPerSEC > 0 && player.GetRadHandler().GetRadStat().Get() > 0)    ||    (GetNYRadConfig().radAgentDieOffSpeedPerSEC < 0 && player.GetRadHandler().GetRadStat().Get() < 9999)    )
				{
					player.GetRadHandler().GetRadStat().Add( -GetNYRadConfig().radAgentDieOffSpeedPerSEC);

					if(player.GetTakenRad() == 0 && GetNYRadConfig().radAgentDieOffSpeedPerSEC < 0)
						player.SetTakenRadServer(-GetNYRadConfig().radAgentDieOffSpeedPerSEC);
				}
		}
		//----------------------------------//

		//SOUND && VFX
				if(   player.GetRadHandler().GetRadStat().Get() >= GetNYRadConfig().stage1Threshold    &&       player.GetRadHandler().GetRadStat().Get() <= GetNYRadConfig().stage2Threshold   )
				{	
					if(Math.RandomFloat01() <= GetNYRadConfig().radPainSoundChanceLow/100)
						player.GetSymptomManager().QueueUpPrimarySymptom(SymptomIDs.SYMPTOM_PAIN_LIGHT);
				}
				else if(   player.GetRadHandler().GetRadStat().Get() > GetNYRadConfig().stage2Threshold)	
				{	
					if(Math.RandomFloat01() <= GetNYRadConfig().radPainSoundChanceHigh/100)
						player.GetSymptomManager().QueueUpPrimarySymptom(SymptomIDs.SYMPTOM_PAIN_HEAVY);
				}


				if(  player.GetRadHandler().GetRadStat().Get() >= GetNYRadConfig().stage2Threshold  )  
				{
					if(player.switchChrome == false)
					{
						player.switchChrome = true;
						player.GetSymptomManager().QueueUpSecondarySymptom( NYRadSymptomIDs.RAD_CHROMATIC );
						//GetGame().ChatPlayer("Attivo CHROME");
					}
				}
				else
				{
					if(player.switchChrome == true)
					{
						player.switchChrome = false;
						player.GetSymptomManager().RemoveSecondarySymptom( NYRadSymptomIDs.RAD_CHROMATIC );
						//GetGame().ChatPlayer("DisAttivo CHROME");
					}
				}
 		//-------------------------------------------------------------------------------------------//

		// MALUS STAGES
			
				// COUGH
				if(  player.GetRadHandler().GetRadStat().Get() >= GetNYRadConfig().stage1Threshold  ) ///// COUGH BLOOD
				{
					// upstream "Cough Start Timer" fix: the timer only advances between events, so the
					// tick that fires a roll does not also count towards the next one
					if ( m_Time1 >= m_NextEvent1 )
					{
						m_Time1 = 0;
						m_NextEvent1 = Math.RandomFloatInclusive( GetNYRadConfig().stage1MinThreshold, GetNYRadConfig().stage1MaxThreshold );

						if(Math.RandomFloat01() <= GetNYRadConfig().coughChancePerTickStage1/100)
						{
							player.GetSymptomManager().QueueUpPrimarySymptom(SymptomIDs.SYMPTOM_COUGH);
							player.AddHealth( "", "Blood", -GetNYRadConfig().bloodLossCoughStage1 );
						}
					}
					else
						m_Time1 += deltaT;
 				}


				// VOMIT
				if(  player.GetRadHandler().GetRadStat().Get() >= GetNYRadConfig().stage2Threshold  )  ////////// VOMIT BLOOD
				{
					m_Time2 += deltaT;
					if ( m_Time2 >= m_NextEvent2 )
					{
						m_Time2 = 0;
 						m_NextEvent2 = Math.RandomFloatInclusive( GetNYRadConfig().stage2MinThreshold, GetNYRadConfig().stage2MaxThreshold );

						if(Math.RandomFloat01() <= GetNYRadConfig().vomitChancePerTickStage2/100)
						{
							SymptomBase symptom = player.GetSymptomManager().QueueUpPrimarySymptom( SymptomIDs.SYMPTOM_VOMIT );

							if( symptom )
								symptom.SetDuration( 4 );
								player.AddHealth( "", "Blood", -GetNYRadConfig().bloodLossVomitStage2 );
						}
					}
 				}
				


				/// CUT CREATE
				if(  player.GetRadHandler().GetRadStat().Get() >= GetNYRadConfig().stage3Threshold  )
				{

					m_Time3 += deltaT;
					if ( m_Time3 >= m_NextEvent3 )
					{
						m_Time3 = 0;
						m_NextEvent3 = Math.RandomFloatInclusive( GetNYRadConfig().stage3MinThreshold, GetNYRadConfig().stage3MaxThreshold );

						if(Math.RandomFloat01() <= GetNYRadConfig().bleedCutChancePerTickStage3/100)
						player.GetBleedingManagerServer().AttemptAddBleedingSource(Math.RandomInt(0, 100));
					}
				}


				// HP LOSS
				if(  player.GetRadHandler().GetRadStat().Get() >= GetNYRadConfig().stage4Threshold  )
				{

					m_Time4 += deltaT;
					if ( m_Time4 >= m_NextEvent4 )
					{
						m_Time4 = 0;
						m_NextEvent4 = Math.RandomFloatInclusive( GetNYRadConfig().stage4MinThreshold, GetNYRadConfig().stage4MaxThreshold );

						if(Math.RandomFloat01() <= GetNYRadConfig().hpLossChancePerTickStage4/100 )
							player.AddHealth( "", "Health", -GetNYRadConfig().hpLossQtyPerTick );
					}
				}

				

				//DEATH
				if(  player.GetRadHandler().GetRadStat().Get() >= GetNYRadConfig().stageCritical && GetNYRadConfig().enableStageCriticalDeath  )
				{
					if(Math.RandomFloat01() <= GetNYRadConfig().deathCriticalStagePerTick/100)
					player.SetHealth(0);	
				}


		//-----------------------------------------------------------------------------------------------------//
	}
};