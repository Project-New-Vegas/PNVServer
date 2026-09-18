// Nuclear bombing scheduler. Drives the event state machine each tick: alarm -> drop FX -> create
// zones (whole-map or panel strike) -> run for the configured duration -> optional cleanup -> standby.
// Ported from NY_RadiationMod (MS.c). Separate modded MissionServer so the radiation MS.c is untouched
// (Enforce chains both OnInit overrides). Filter/Wreck loads dropped (not in this fork).

modded class MissionServer
{
	protected bool offsetBombingCheck;
	protected float timerinoClosingBombing,timerStandbyBombing,tempTIMERBomb;
	protected int offsetBombing;
	protected ref array<Man> playersBOMB;
	protected bool bombingHappened = false;
	protected bool vfx_Sent = false;
	protected bool m_SpegniEventoBombing = false;
	protected float minThresholdArtillery = 13.0;
	protected float timerinoOpeningBombing = 0;
	protected float sumTimeBombEvent = 0;

	override void OnInit()
	{
		super.OnInit();

		// Runs in OnInit rather than the constructor so the bombing config files are
		// generated reliably at server start (the mission constructor runs too early).
		if (GetGame().IsServer())
		{
			GetBombingTrimConfig();

			BombingTriggerConfig config_RADBB;
			BombingConfig555.UpgradeConfig("BombingZones.json", config_RADBB);
			GetDayZGame().SetNYBombingConfig(config_RADBB);

			BombingZone.ClearInstance();
			GetRadBombMap.GetInstance();

			playersBOMB = new array<Man>();

			// Collect bombing zone centres for the nuclear panel map
			config_RADBB = GetDayZGame().GetNYBombingConfig();
			for ( int i=0; i < config_RADBB.m_BombingTrigger.Count(); i++)
			{
				GetDayZGame().arrayBOMBINGLocations.Insert(config_RADBB.m_BombingTrigger.Get(i).radiationCenter.ToVector() );
			}
		}
	}

	override void OnUpdate(float timeslice)
	{
		super.OnUpdate(timeslice);

		if( GetGame().IsServer() && GetBombingTrimConfig().enableBombing)
			BombingScheduler(timeslice);
	}

	void BombingScheduler(float timeslice)
	{
		// Generate a random per-cycle offset once
		if(offsetBombingCheck == false)
		{
			offsetBombingCheck = true;
			offsetBombing = Math.RandomIntInclusive(-GetBombingTrimConfig().bombingOffset,GetBombingTrimConfig().bombingOffset);
		}

		// Panel request can force-start the countdown
		if(GetDayZGame().bombingNuclearPanelRequest )
		{
			if(GetDayZGame().bombingNuclearRequestCONFIRMED)
			{
				if(!GetDayZGame().m_MandaAllarmeBombing && !GetDayZGame().m_EventoSwitchOnBombing && !GetDayZGame().m_StandbyCheckBombing)
				{
					float forceTime = GetBombingTrimConfig().serverTimerStartBombing + offsetBombing - GetBombingTrimConfig().adviceTimerBombing;
					timerinoOpeningBombing = forceTime - GetBombingTrimConfig().waitBeforeStartingEventPanelButton;
				}

				GetDayZGame().bombingNuclearPanelRequest = false;
			}
		}
		else
		{
			if( timerinoOpeningBombing > ( GetBombingTrimConfig().serverTimerStartBombing + offsetBombing - GetBombingTrimConfig().adviceTimerBombing ) && !GetDayZGame().m_StandbyCheckBombing )
			{
				// ALARM (radio-gated)
				if( GetDayZGame().m_MandaAllarmeBombing == false)
				{
					GetDayZGame().m_MandaAllarmeBombing = true;
					GetDayZGame().m_EventoSwitchOnBombing = false;

					if(GetBombingTrimConfig().enableAdviceBombing == true)
					{
						GetGame().GetPlayers(playersBOMB);
						foreach(Man man : playersBOMB)
						{
							PlayerBase playerBB;
							if (Class.CastTo(playerBB, man))
							{
								if(GetBombingTrimConfig().enableAdviceOnlyToPersonalRadio)
									GetGame().RPCSingleParam(playerBB, ALLARME_BOMBING, NULL, true, playerBB.GetIdentity() );
								else
									GetGame().RPCSingleParam(playerBB, ALLARME_BOMBING_NORADIO, NULL, true, playerBB.GetIdentity() );
							}
						}
					}
				}

				if( timerinoOpeningBombing > ( GetBombingTrimConfig().serverTimerStartBombing + offsetBombing) )
				{
					// DROP FX on everyone
					if( GetDayZGame().m_EventoSwitchOnBombing == false)
					{
						GetDayZGame().m_EventoSwitchOnBombing = true;
						timerinoClosingBombing = 0;
						offsetBombing		=  Math.RandomIntInclusive( -GetBombingTrimConfig().bombingOffset,GetBombingTrimConfig().bombingOffset );
						sumTimeBombEvent	= GetBombingTrimConfig().lastingTimeWholeMapBombed + offsetBombing + minThresholdArtillery;

						GetGame().GetPlayers(playersBOMB);
						foreach(Man man2 : playersBOMB)
						{
							PlayerBase playerBBB;
							if (Class.CastTo(playerBBB, man2))
							{
								if(GetBombingTrimConfig().AllMapEvent && !GetDayZGame().activatedByPanel)
									GetGame().RPCSingleParam(playerBBB, DROP_BOMBING, NULL, true, playerBBB.GetIdentity() );
								else
								{
									if(GetDayZGame().selectedBomb == 0 && GetDayZGame().selectedCoords == "0 0 0")
									{
										if(GetBombingTrimConfig().AllMapEvent)
											GetGame().RPCSingleParam(playerBBB, DROP_BOMBING, NULL, true, playerBBB.GetIdentity() );
										else
											GetGame().RPCSingleParam(playerBBB, DROP_BOMBING_NOFX, NULL, true, playerBBB.GetIdentity() );
									}
									else
									{
										GetGame().RPCSingleParam(playerBBB, DROP_BOMBING_NOFX, NULL, true, playerBBB.GetIdentity() );
									}
								}
							}
						}
					}

					// RUN + create zones once the audio culminates
					if(!m_SpegniEventoBombing && GetDayZGame().m_EventoSwitchOnBombing && timerinoClosingBombing < sumTimeBombEvent)
					{
						timerinoClosingBombing	+= timeslice;

						if( timerinoClosingBombing > minThresholdArtillery )
						{
							if(!bombingHappened)
							{
								bombingHappened = true;

								if(!GetDayZGame().activatedByPanel)
								{
									if(GetBombingTrimConfig().AllMapEvent)
										GetDayZGame().SetBombingEvent(true);

									BombingZone.GetInstance();
								}
								else
								{
									if(GetDayZGame().selectedBomb == 0 && GetDayZGame().selectedCoords == "0 0 0")
									{
										if(GetBombingTrimConfig().AllMapEvent)
											GetDayZGame().SetBombingEvent(true);

										BombingZone.GetInstance();
									}
									else
									{
										BombingZone.GetInstance(GetDayZGame().selectedCoords, true, GetDayZGame().selectedBomb);
									}
								}
							}
						}
					}
					else
					{
						if( !m_SpegniEventoBombing)
							m_SpegniEventoBombing = true;

						if( GetDayZGame().m_MandaAllarmeBombing)
							GetDayZGame().m_MandaAllarmeBombing = false;

						if( bombingHappened)
							bombingHappened = false;

						if(vfx_Sent)
							vfx_Sent = false;

						if(GetDayZGame().GetBombingEvent() && GetBombingTrimConfig().AllMapEvent )
							GetDayZGame().SetBombingEvent(false);

						if(GetDayZGame().m_EventoSwitchOnBombing)
							GetDayZGame().m_EventoSwitchOnBombing = false;

						if(GetBombingTrimConfig().AllMapEvent)
						{
							GetGame().GetPlayers(playersBOMB);
							foreach(Man man4 : playersBOMB)
							{
								PlayerBase playerBBBBB;
								if (Class.CastTo(playerBBBBB, man4))
								{
									if(!playerBBBBB.GetIsInRadTrigger() )
										GetGame().RPCSingleParam(playerBBBBB, STOP_RADBOMBEFX, NULL, true, playerBBBBB.GetIdentity() );
								}
							}
						}
					}
				}
				else
					timerinoOpeningBombing	+= timeslice;
			}
			else
			{
				if(!GetDayZGame().m_StandbyCheckBombing)
					timerinoOpeningBombing	 += timeslice;
			}

			// END of event
			if(m_SpegniEventoBombing)
			{
				timerinoOpeningBombing  = 0;
				timerinoClosingBombing  = 0;
				timerStandbyBombing     = 0;
				m_SpegniEventoBombing = false;
				GetDayZGame().m_StandbyCheckBombing = true;

				if(GetBombingTrimConfig().cleanZonesAfterEndOfEvent)
				{
					// walk the map by key: event zones are keyed by config index, cleanable panel bombs
					// by 1000 and up (CreateBombTrigger), so an index-based Get() would skip the latter
					for ( int i=0; i < GetRadBombMap.GetInstance().BombTriggers.Count(); i++)
					{
						int zoneKey = GetRadBombMap.GetInstance().BombTriggers.GetKey(i);
						BombTrigger btrigg = GetRadBombMap.GetInstance().BombTriggers.Get(zoneKey);
						RadExternalParticleCenter centralvfx = GetRadBombMap.GetInstance().CenterEFXArray.Get(zoneKey);
						PNV_RadOreBomb cumulobomb = GetRadBombMap.GetInstance().RadWasteBombArray.Get(zoneKey);

						ref array<RadExternalParticle> externalvfx = GetRadBombMap.GetInstance().ExternalEFXArray.Get(zoneKey);
						if(externalvfx)
						{
							for(int d = 0;d < externalvfx.Count(); d++)
							{
								RadExternalParticle externalEFX = externalvfx.Get(d);
								if(externalEFX)
									externalEFX.DeleteSafe();
							}
						}

						if(cumulobomb)
							cumulobomb.DeleteSafe();
						if(centralvfx)
							centralvfx.DeleteSafe();
						if(btrigg)
							btrigg.DeleteSafe();
					}

					GetRadBombMap.ClearInstance();
				}

				BombingZone.ClearInstance();
			}

			// STANDBY
			if(GetDayZGame().m_StandbyCheckBombing)
			{
				timerStandbyBombing += timeslice;

				if(timerStandbyBombing >= GetBombingTrimConfig().serverStandByTimerBombing)
				{
					GetDayZGame().m_StandbyCheckBombing = false;

					GetDayZGame().selectedBomb = 0;
					GetDayZGame().selectedCoords = "0 0 0";
					GetDayZGame().activatedByPanel = false;
					GetDayZGame().bombingNuclearRequestCONFIRMED = false;

					GetRadBombMap.GetInstance();

					offsetBombingCheck = false;
				}
			}
		}
	}

	void SendUnconPlayers()
	{
		GetGame().GetPlayers(playersBOMB);
		foreach(Man man : playersBOMB)
		{
			PlayerBase playerBB;
			if (Class.CastTo(playerBB, man))
			{
				if( !playerBB.IsInTrapBomb() )
					playerBB.GiveShock( -GetBombingTrimConfig().ShockQuantityOnImpact );
			}
		}
	}
};
