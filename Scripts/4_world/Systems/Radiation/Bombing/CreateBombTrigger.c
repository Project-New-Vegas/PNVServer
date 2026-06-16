// Bomb-zone manager. GetRadBombMap tracks active bomb zones/particles/waste; BombingZone creates
// them — either a single panel-launched strike (with intensity tier) or all scheduled zones from
// BombingZones.json. Ported from NY_RadiationMod (CreateBombTrigger SERVER.c) with PNV adaptations:
//  - NY_RadOreBomb -> PNV_RadOreBomb
//  - SetProtectionFilter() calls dropped (BombTrigger extends our RadTrigger, percentage model)
//  - box radius computed the PNV way (Math.Max distance), not GetRadius(mins,maxs)
//  - kill loops use the IsInTrapBomb* guards (Decision 4: rad creatures exempt)

class GetRadBombMap
{
	protected static ref GetRadBombMap Instance;

	ref map<int,BombTrigger>                      BombTriggers;
	ref map<int,RadExternalParticleCenter>        CenterEFXArray;
	ref map<int,PNV_RadOreBomb>                   RadWasteBombArray;
	ref map<int,ref array <RadExternalParticle>>  ExternalEFXArray;

	void GetRadBombMap()
	{
		BombTriggers      = new map<int, BombTrigger>();
		CenterEFXArray    = new map<int, RadExternalParticleCenter>();
		RadWasteBombArray = new map<int, PNV_RadOreBomb>();
		ExternalEFXArray  = new map<int,ref array <RadExternalParticle>>();
	}

	static GetRadBombMap GetInstance()
	{
		if (!Instance)
			Instance = new GetRadBombMap();
		return Instance;
	}

	static void ClearInstance()
	{
		if(Instance)
			Instance = null;
	}
}

class BombingZone
{
	protected static ref BombingZone Instance;

	static BombingZone GetInstance(vector panelPos = "0 0 0", bool activatedByPanel = false, int bombIntensity = 0)
	{
		if (!Instance)
			Instance = new BombingZone(panelPos, activatedByPanel, bombIntensity);
		return Instance;
	}

	static void ClearInstance()
	{
		Instance = null;
	}

	void BombingZone(vector panelPos = "0 0 0", bool activatedByPanel = false, int bombIntensity = 0 )
	{
		BombingTriggerConfig config = GetDayZGame().GetNYBombingConfig();

		BombTrigger trigger;
		RadExternalParticleCenter radExtPartCenter;
		PNV_RadOreBomb radWaste;
		vector mins, maxs;
		float radius,height,cleanableR;
		string posrot, pos, rot;
		TStringArray loc;
		float   offset;
		bool	randomizeIntensityL;
		float	randomizerSpawnL;
		float	intensityMinL;
		float	intensityMaxL;
		float   finalBombRadius;

		if(activatedByPanel)
		{
			posrot = panelPos.ToString();
			loc = new TStringArray;
			posrot.Split( "|", loc );
			pos = loc.Get(0);
			rot = loc.Get(1);
			float safeDistance;
			float unconDistance;
			float shockValue;

			if (!rot)
			{
				pos = panelPos.ToString();
				rot = "0 0 0";
			}

			radWaste = PNV_RadOreBomb.Cast( GetGame().CreateObjectEx( "PNV_RadOreBomb", panelPos, ECE_NOPERSISTENCY_WORLD ) );
			radWaste.SetAssoZone(1000);

			RadExternalParticleCenter part = RadExternalParticleCenter.Cast(GetGame().CreateObjectEx("RadExternalParticleCenter", panelPos, ECE_NOPERSISTENCY_WORLD));

			if(bombIntensity == 1)
			{
				if(GetBombingTrimConfig().SelectedBombFromPanelRandomizeRadius)
					radius = Math.RandomFloatInclusive(GetBombingTrimConfig().SelectedBombFromPanelMINBombRadiusMin,GetBombingTrimConfig().SelectedBombFromPanelMINBombRadiusMax);
				else
					radius = GetBombingTrimConfig().SelectedBombFromPanelMINBombRadiusMax;

				if(GetBombingTrimConfig().SelectedBombFromPanelRandomizeHeight)
					height = Math.RandomFloatInclusive(GetBombingTrimConfig().SelectedBombFromPanelMINHeightMin,GetBombingTrimConfig().SelectedBombFromPanelMINHeightMax);
				else
					height = GetBombingTrimConfig().SelectedBombFromPanelMINHeightMax;

				safeDistance = GetBombingTrimConfig().explosionsDeadlyRadiusMINBomb;
				unconDistance = GetBombingTrimConfig().radiusFromCenterExcludedTheKillingRadiusMINBomb;
				shockValue = GetBombingTrimConfig().ShockQuantityOnImpactMIN;
			}
			else if(bombIntensity == 2)
			{
				if(GetBombingTrimConfig().SelectedBombFromPanelRandomizeRadius)
					radius = Math.RandomFloatInclusive(GetBombingTrimConfig().SelectedBombFromPanelMIDBombRadiusMin,GetBombingTrimConfig().SelectedBombFromPanelMIDBombRadiusMax);
				else
					radius = GetBombingTrimConfig().SelectedBombFromPanelMIDBombRadiusMax;

				if(GetBombingTrimConfig().SelectedBombFromPanelRandomizeHeight)
					height = Math.RandomFloatInclusive(GetBombingTrimConfig().SelectedBombFromPanelMIDHeightMin,GetBombingTrimConfig().SelectedBombFromPanelMIDHeightMax);
				else
					height = GetBombingTrimConfig().SelectedBombFromPanelMIDHeightMax;

				safeDistance = GetBombingTrimConfig().explosionsDeadlyRadiusMIDBomb;
				unconDistance = GetBombingTrimConfig().radiusFromCenterExcludedTheKillingRadiusMIDBomb;
				shockValue = GetBombingTrimConfig().ShockQuantityOnImpactMID;
			}
			else if(bombIntensity == 3)
			{
				if(GetBombingTrimConfig().SelectedBombFromPanelRandomizeRadius)
					radius = Math.RandomFloatInclusive(GetBombingTrimConfig().SelectedBombFromPanelMAXBombRadiusMin,GetBombingTrimConfig().SelectedBombFromPanelMAXBombRadiusMax);
				else
					radius = GetBombingTrimConfig().SelectedBombFromPanelMAXBombRadiusMax;

				if(GetBombingTrimConfig().SelectedBombFromPanelRandomizeHeight)
					height = Math.RandomFloatInclusive(GetBombingTrimConfig().SelectedBombFromPanelMAXHeightMin,GetBombingTrimConfig().SelectedBombFromPanelMAXHeightMax);
				else
					height = GetBombingTrimConfig().SelectedBombFromPanelMAXHeightMax;

				safeDistance = GetBombingTrimConfig().explosionsDeadlyRadiusMAXBomb;
				unconDistance = GetBombingTrimConfig().radiusFromCenterExcludedTheKillingRadiusMAXBomb;
				shockValue = GetBombingTrimConfig().ShockQuantityOnImpactMAX;
			}

			vector trimSpawnNP = panelPos;
			trimSpawnNP[1] = trimSpawnNP[1] - (height/2);
			trigger = BombTrigger.Cast(GetGame().CreateObject("BombTrigger", trimSpawnNP));

			if(bombIntensity == 1)
			{
				if(GetBombingTrimConfig().SelectedBombFromPanelRandomizeIntensity )
					trigger.SetRadiationQty( Math.RandomFloatInclusive(GetBombingTrimConfig().SelectedBombFromPanelMINBombRadiationMin,GetBombingTrimConfig().SelectedBombFromPanelMINBombRadiationMax));
				else
					trigger.SetRadiationQty(GetBombingTrimConfig().SelectedBombFromPanelMINBombRadiationMax);
			}
			else if(bombIntensity == 2)
			{
				if(GetBombingTrimConfig().SelectedBombFromPanelRandomizeIntensity )
					trigger.SetRadiationQty( Math.RandomFloatInclusive(GetBombingTrimConfig().SelectedBombFromPanelMIDBombRadiationMin,GetBombingTrimConfig().SelectedBombFromPanelMIDBombRadiationMax));
				else
					trigger.SetRadiationQty(GetBombingTrimConfig().SelectedBombFromPanelMIDBombRadiationMax);
			}
			else if(bombIntensity == 3)
			{
				if(GetBombingTrimConfig().SelectedBombFromPanelRandomizeIntensity )
					trigger.SetRadiationQty( Math.RandomFloatInclusive(GetBombingTrimConfig().SelectedBombFromPanelMAXBombRadiationMin,GetBombingTrimConfig().SelectedBombFromPanelMAXBombRadiationMax));
				else
					trigger.SetRadiationQty(GetBombingTrimConfig().SelectedBombFromPanelMAXBombRadiationMax);
			}

			trigger.SetOrientation(rot.ToVector());
			trigger.SetCollisionCylinder(radius , height);
			trigger.SetRadius(radius);

			if(GetNYRadConfig().enableParticlesRadZones)
				CreateCircumferenceParticlesBOMB(panelPos, radius, true);

			trigger.SetTriggerName("");
			trigger.SetWholeOrScaled(		GetBombingTrimConfig().SelectedBombFromPanelWholeOrScaled			);
			trigger.SetPercentageApplied(	GetBombingTrimConfig().SelectedBombFromPanelPercentageAbsorbed  	);
			trigger.SetCenter(panelPos);
			trigger.SetProtection();

			Print("NUCLEAR STRIKE DROPPED at " + trimSpawnNP + " QTY:" + trigger.GetRadiationQty() + " R:" + radius + " H:" + height );

			// Blast kill/shock/creature checks use the SURFACE impact point (panelPos), NOT trimSpawnNP.
			// trimSpawnNP is the radiation-column centre, lowered by height/2 (up to ~999m underground),
			// so distance checks against it would never catch surface entities. Flatten Y so the radius is
			// a true horizontal ring at the impact site regardless of terrain height under the player.
			vector blastCenter = panelPos;
			blastCenter[1] = 0;

			// --- blast kill / shock (players) ---
			array<Man> players = {};
			GetGame().GetPlayers(players);
			foreach (Man man55: players)
			{
				PlayerBase player;
				if( !Class.CastTo(player, man55) )
					continue;

				vector pFlat = player.GetPosition();
				pFlat[1] = 0;
				float pDist = vector.Distance(pFlat, blastCenter);

				if( pDist < safeDistance )
				{
					if( !player.IsInTrapBomb())
						player.SetHealth("", "Health", 0);	// reliable scripted kill (HeatDamage ammo is undefined in CfgAmmo)
				}
				else if( GetBombingTrimConfig().unconIfCloseToBombImpactNotProtected && pDist < unconDistance )
				{
					if( !player.IsInTrapBomb())
						player.GiveShock(-shockValue);
				}
			}

			// --- blast kill (creatures; rad-empowered ones exempt) ---
			ref array<Object> nearest_zombies = new array<Object>();
			ref array<CargoBase> output_zombies = new array<CargoBase>();
			GetGame().GetObjectsAtPosition3D(panelPos, safeDistance, nearest_zombies, output_zombies);

			for(int a = 0; a < nearest_zombies.Count(); a++)
			{
				Object nearest_object = nearest_zombies.Get(a);
				if(nearest_object)
				{
					EntityAI nearest_entity = EntityAI.Cast(nearest_object);
					if(nearest_entity && nearest_entity.IsInherited(ZombieBase) )
					{
						ZombieBase tutti = ZombieBase.Cast(nearest_entity);
						if(tutti && !tutti.IsInTrapBombZombie())
							tutti.SetHealth("", "Health", 0);
					}

					if(nearest_entity && nearest_entity.IsInherited(AnimalBase) )
					{
						AnimalBase tutti1 = AnimalBase.Cast(nearest_entity);
						if(tutti1 && !tutti1.IsInTrapBombAnimal())
							tutti1.SetHealth("", "Health", 0);
					}
				}
			}
		}
		else
		{
			int existingZonesCount = GetRadBombMap.GetInstance().BombTriggers.Count();

			for ( int i=0; i < config.m_BombingTrigger.Count(); i++)
			{
				BombTrigger existingTrigger = GetRadBombMap.GetInstance().BombTriggers.Get(i);
				if(existingTrigger)
					continue; // zone already exists from a previous event

				posrot = config.m_BombingTrigger.Get(i).radiationCenter;
				loc = new TStringArray;
				posrot.Split( "|", loc );
				pos = loc.Get(0);
				rot = loc.Get(1);
				randomizerSpawnL    = config.m_BombingTrigger.Get(i).randomizerSpawn;
				mins				= config.m_BombingTrigger.Get(i).triggerMins.ToVector();
				maxs				= config.m_BombingTrigger.Get(i).triggerMaxs.ToVector();
				radius				= config.m_BombingTrigger.Get(i).triggerRadius;
				height				= config.m_BombingTrigger.Get(i).triggerHeight;
				offset				= config.m_BombingTrigger.Get(i).triggerOffset;
				cleanableR			= config.m_BombingTrigger.Get(i).cleanable;
				randomizeIntensityL = config.m_BombingTrigger.Get(i).randomizeIntensity;
				intensityMinL		= config.m_BombingTrigger.Get(i).intensityMin;
				intensityMaxL		= config.m_BombingTrigger.Get(i).intensityMax;

				if (!rot)
				{
					pos = config.m_BombingTrigger.Get(i).radiationCenter;
					rot = "0 0 0";
				}

				if( Math.RandomFloat01() <= randomizerSpawnL/100 )
				{
					if(Math.RandomFloat01() <= cleanableR/100 )
					{
						radWaste = PNV_RadOreBomb.Cast( GetGame().CreateObjectEx( "PNV_RadOreBomb", pos.ToVector(), ECE_NOPERSISTENCY_WORLD ) );
						radWaste.SetAssoZone(i);
						GetRadBombMap.GetInstance().RadWasteBombArray.Set(i,radWaste);
					}
					else
						GetRadBombMap.GetInstance().RadWasteBombArray.Set(i,null);
					radWaste = null;

					radExtPartCenter = RadExternalParticleCenter.Cast(GetGame().CreateObjectEx("RadExternalParticleCenter", pos.ToVector(), ECE_NOPERSISTENCY_WORLD));
					GetRadBombMap.GetInstance().CenterEFXArray.Set(i,radExtPartCenter);

					if (radius == 0)
					{
						trigger = BombTrigger.Cast(GetGame().CreateObject("BombTrigger", pos.ToVector()));
						trigger.SetOrientation(rot.ToVector());

						mins[0] = mins[0] + Math.RandomFloatInclusive( -offset, 0 );
						mins[1] = mins[1] + Math.RandomFloatInclusive( -offset, 0 );
						mins[2] = mins[2] + Math.RandomFloatInclusive( -offset, 0 );
						maxs[0] = maxs[0] + Math.RandomFloatInclusive( 0, offset );
						maxs[1] = maxs[1] + Math.RandomFloatInclusive( 0, offset );
						maxs[2] = maxs[2] + Math.RandomFloatInclusive( 0, offset );

						trigger.SetExtents(mins, maxs);

						float maxV  = Math.AbsFloat(vector.Distance(mins, "0 0 0"));
						float maxV2 = Math.AbsFloat(vector.Distance(maxs, "0 0 0"));
						finalBombRadius = Math.Max(maxV,maxV2);
						trigger.SetRadius(finalBombRadius);
					}
					else
					{
						vector trimSpawn = pos.ToVector();
						trimSpawn[1] = trimSpawn[1] - (height/2);

						trigger = BombTrigger.Cast(GetGame().CreateObject("BombTrigger", trimSpawn));
						trigger.SetOrientation(rot.ToVector());
						finalBombRadius = radius + Math.RandomFloatInclusive(-offset,offset);
						trigger.SetCollisionCylinder(finalBombRadius, height);
						trigger.SetRadius(finalBombRadius);
					}

					trigger.SetTriggerName(			config.m_BombingTrigger.Get(i).name						);
					trigger.SetWholeOrScaled(		config.m_BombingTrigger.Get(i).wholeOrScaled				);
					trigger.SetPercentageApplied(	config.m_BombingTrigger.Get(i).percentageAppliedOutToIn   );
					trigger.SetCenter(pos.ToVector());
					trigger.SetProtection();

					if(randomizeIntensityL == true)
						trigger.SetRadiationQty( Math.RandomFloatInclusive(intensityMinL,intensityMaxL));
					else
						trigger.SetRadiationQty(intensityMaxL);

					if(GetNYRadConfig().enableParticlesRadZones)
						CreateCircumferenceParticlesBOMB(pos.ToVector(), finalBombRadius, false, i);

					GetRadBombMap.GetInstance().BombTriggers.Set(i,trigger);
					Print("Bomb Zone " + i + " at " + pos + " QTY:" + trigger.GetRadiationQty() );

					// Surface impact point for blast kill (do NOT lower by height/2 — that buries the centre).
					// Flatten Y so the kill radius is a true horizontal ring regardless of terrain height.
					vector blastCenter1 = pos.ToVector();
					blastCenter1[1] = 0;
					float deadlyR = GetBombingTrimConfig().explosionsDeadlyRadiusAllMapBombed;
					float unconR  = GetBombingTrimConfig().radiusFromCenterExcludedTheKillingRadiusAllMap;

					// --- blast kill / shock (players) ---
					array<Man> players1 = {};
					GetGame().GetPlayers(players1);
					foreach (Man man2: players1)
					{
						PlayerBase player1;
						if( !Class.CastTo(player1, man2) )
							continue;

						vector pFlat1 = player1.GetPosition();
						pFlat1[1] = 0;
						float pDist1 = vector.Distance(pFlat1, blastCenter1);

						if( pDist1 < deadlyR )
						{
							if( !player1.IsInTrapBomb())
								player1.SetHealth("", "Health", 0);
						}
						else if( GetBombingTrimConfig().unconIfCloseToBombImpactNotProtected && pDist1 < unconR )
						{
							if( !player1.IsInTrapBomb())
								player1.GiveShock(-GetBombingTrimConfig().ShockQuantityOnImpact);
						}
					}

					// --- blast kill (creatures; rad-empowered ones exempt) ---
					ref array<Object> nearest_zombies1 = new array<Object>();
					ref array<CargoBase> output_zombies1 = new array<CargoBase>();
					GetGame().GetObjectsAtPosition3D(pos.ToVector(), deadlyR, nearest_zombies1, output_zombies1);

					for(int v = 0; v < nearest_zombies1.Count(); v++)
					{
						Object nearest_object1 = nearest_zombies1.Get(v);
						if(nearest_object1 && nearest_object1.IsInherited(ZombieBase) )
						{
							ZombieBase tutti11 = ZombieBase.Cast(nearest_object1);
							if(tutti11 && !tutti11.IsInTrapBombZombie())
								tutti11.SetHealth("", "Health", 0);
						}

						if(nearest_object1 && nearest_object1.IsInherited(AnimalBase) )
						{
							AnimalBase tutti111 = AnimalBase.Cast(nearest_object1);
							if(tutti111 && !tutti111.IsInTrapBombAnimal())
								tutti111.SetHealth("", "Health", 0);
						}
					}
				}
			}
		}
	}

	void CreateCircumferenceParticlesBOMB(vector center, float radiusP, bool activatedByPlayer = false, int counter = -1)
	{
		vector centerPosition = center;
		float radius = radiusP;
		RadExternalParticle extParticleEFX;
		float xMODULED, zMODULED, yMODULED;
		vector particlePosition;

		int totalParticleCount;
		if (radius <= 50)
			totalParticleCount = Math.Max(40, Math.Round(radius * 1.2));
		else if (radius <= 200)
			totalParticleCount = Math.Max(80, Math.Round(60 + (radius - 50) * 0.8));
		else if (radius <= 500)
			totalParticleCount = Math.Max(220, Math.Round(200 + (radius - 200) * 0.6));
		else
			totalParticleCount = Math.Max(400, Math.Min(600, Math.Round(380 + (radius - 500) * 0.3)));

		ref array<RadExternalParticle> localArray = new array<RadExternalParticle>();

		int borderParticles = Math.Round(totalParticleCount * 0.4);
		int areaParticles = totalParticleCount - borderParticles;

		if (borderParticles > 0)
		{
			float angleStep = 360.0 / borderParticles;
			for (int i = 0; i < borderParticles; i++)
			{
				float currentAngle = Math.DEG2RAD * (angleStep * i);
				xMODULED = centerPosition[0] + radius * Math.Cos(currentAngle);
				zMODULED = centerPosition[2] + radius * Math.Sin(currentAngle);
				yMODULED = GetGame().SurfaceY(xMODULED, zMODULED);

				particlePosition = Vector(xMODULED, yMODULED, zMODULED);
				extParticleEFX = RadExternalParticle.Cast(GetGame().CreateObjectEx("RadExternalParticle", particlePosition, ECE_NOPERSISTENCY_WORLD));

				if(!activatedByPlayer)
					localArray.Insert(extParticleEFX);
			}
		}

		for (int j = 0; j < areaParticles; j++)
		{
			float randomRadius = radius * Math.Sqrt(Math.RandomFloat01());
			float randomAngle = Math.RandomFloat01() * 360.0 * Math.DEG2RAD;

			xMODULED = centerPosition[0] + randomRadius * Math.Cos(randomAngle);
			zMODULED = centerPosition[2] + randomRadius * Math.Sin(randomAngle);
			yMODULED = GetGame().SurfaceY(xMODULED, zMODULED);

			particlePosition = Vector(xMODULED, yMODULED, zMODULED);
			extParticleEFX = RadExternalParticle.Cast(GetGame().CreateObjectEx("RadExternalParticle", particlePosition, ECE_NOPERSISTENCY_WORLD));

			if(!activatedByPlayer)
				localArray.Insert(extParticleEFX);
		}

		if(!activatedByPlayer)
			GetRadBombMap.GetInstance().ExternalEFXArray.Set(counter, localArray );
	}
};
