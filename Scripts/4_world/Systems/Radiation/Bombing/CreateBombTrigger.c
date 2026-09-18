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

			// The waste item is what makes a bomb zone cleanable (burying it removes the zone). Panel
			// bombs get one only when makeSingleBombingFromPanelCleanable is on, keyed by the first
			// free slot from 1000 up so several panel bombs can coexist with the event zones (0..N).
			int panelAssoZone = 1000;
			if(GetBombingTrimConfig().makeSingleBombingFromPanelCleanable)
			{
				BombTrigger slotTrigger = GetRadBombMap.GetInstance().BombTriggers.Get(panelAssoZone);
				while(slotTrigger)
				{
					panelAssoZone += 1;
					slotTrigger = GetRadBombMap.GetInstance().BombTriggers.Get(panelAssoZone);
				}

				radWaste = PNV_RadOreBomb.Cast( GetGame().CreateObjectEx( "PNV_RadOreBomb", GetGroundOrRoofSpawnPos(panelPos), ECE_NOPERSISTENCY_WORLD ) );
				radWaste.SetAssoZone(panelAssoZone);
			}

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

			if(GetBombingTrimConfig().makeSingleBombingFromPanelCleanable)
			{
				// registered like an event zone so burying the waste removes trigger, centre and fog
				GetRadBombMap.GetInstance().BombTriggers.Set(panelAssoZone, trigger);
				GetRadBombMap.GetInstance().CenterEFXArray.Set(panelAssoZone, part);
				GetRadBombMap.GetInstance().RadWasteBombArray.Set(panelAssoZone, radWaste);
			}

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
				CreateCircumferenceParticlesBOMB(panelPos, radius, !GetBombingTrimConfig().makeSingleBombingFromPanelCleanable, panelAssoZone);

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

			BlastRing(panelPos, blastCenter, safeDistance, unconDistance, shockValue);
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
						radWaste = PNV_RadOreBomb.Cast( GetGame().CreateObjectEx( "PNV_RadOreBomb", GetGroundOrRoofSpawnPos(pos.ToVector()), ECE_NOPERSISTENCY_WORLD ) );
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

					BlastRing(pos.ToVector(), blastCenter1, deadlyR, unconR, GetBombingTrimConfig().ShockQuantityOnImpact);
				}
			}
		}
	}

	// Everything the impact ring does at one bomb site: kill / shock players, kill creatures,
	// wreck vehicles, delete base-building parts - each behind its BombingTrim.json switch
	// (upstream "damage to base buildings and vehicles"). impactPos is the surface impact point
	// used for the object query; flatCenter is the same point with Y flattened so player
	// distance is horizontal (see the notes at the call sites).
	void BlastRing(vector impactPos, vector flatCenter, float deadlyR, float unconR, float shockValue)
	{
		BombingTrimConfig trim = GetBombingTrimConfig();

		if(trim.enableKillPlayers)
		{
			array<Man> players = {};
			GetGame().GetPlayers(players);
			foreach (Man man: players)
			{
				PlayerBase player;
				if( !Class.CastTo(player, man) )
					continue;

				vector pFlat = player.GetPosition();
				pFlat[1] = 0;
				float pDist = vector.Distance(pFlat, flatCenter);

				if( pDist < deadlyR )
				{
					if( !player.IsInTrapBomb())
						player.SetHealth("", "Health", 0);	// reliable scripted kill (HeatDamage ammo is undefined in CfgAmmo)
				}
				else if( trim.unconIfCloseToBombImpactNotProtected && pDist < unconR )
				{
					if( !player.IsInTrapBomb())
						player.GiveShock(-shockValue);
				}
			}
		}

		if(!trim.enableKillZombies && !trim.enableKillAnimals && !trim.enableDestroyCars && !trim.enableDestroyBaseBuildings)
			return;

		array<Object> nearest = new array<Object>();
		array<CargoBase> nearestCargo = new array<CargoBase>();
		GetGame().GetObjectsAtPosition3D(impactPos, deadlyR, nearest, nearestCargo);

		for(int a = 0; a < nearest.Count(); a++)
		{
			BlastHitObject(nearest.Get(a));
		}
	}

	// One object caught in the blast ring. Rad-empowered creatures (CreatureBombGuards) are exempt as before.
	void BlastHitObject(Object obj)
	{
		EntityAI ent = EntityAI.Cast(obj);
		if(!ent)
			return;

		BombingTrimConfig trim = GetBombingTrimConfig();

		if(ent.IsInherited(ZombieBase))
		{
			ZombieBase zed = ZombieBase.Cast(ent);
			if(trim.enableKillZombies && zed && !zed.IsInTrapBombZombie())
				zed.SetHealth("", "Health", 0);
			return;
		}

		if(ent.IsInherited(AnimalBase))
		{
			AnimalBase animal = AnimalBase.Cast(ent);
			if(trim.enableKillAnimals && animal && !animal.IsInTrapBombAnimal())
				animal.SetHealth("", "Health", 0);
			return;
		}

		if(ent.IsInherited(CarScript))
		{
			CarScript car = CarScript.Cast(ent);
			// delayed: the fog burst created in this same tick saturates entity creation and the
			// wheel -> ruined-wheel swap fails inside it (upstream note)
			if(trim.enableDestroyCars && car)
				GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DestroyCarParts, 500, false, car);
			return;
		}

		if(trim.enableDestroyBaseBuildings && ent.IsInherited(BaseBuildingBase))
			ent.DeleteSafe();
	}

	// Wreck a vehicle caught in the blast: every wheel and spare ruined, engine ruined, the vital
	// attachments (battery, radiator, plugs) ruined, doors damaged, then an explosion and a kick.
	void DestroyCarParts(CarScript car)
	{
		if(!car)
			return;

		int wheelCount = car.WheelCount();
		for (int h = 0; h < wheelCount; h++)
		{
			RuinCarAttachment(car.WheelGetEntity(h));
		}

		RuinSpareWheel(car, "V3SWheel_Spare_1");
		RuinSpareWheel(car, "V3SWheel_Spare_2");
		RuinSpareWheel(car, "NivaWheel_Spare_1");
		RuinSpareWheel(car, "CivSedanWheel_Spare_1");
		RuinSpareWheel(car, "Truck_01_Wheel_Spare_1");
		RuinSpareWheel(car, "Truck_01_Wheel_Spare_2");
		RuinSpareWheel(car, "Hatchback_02_Wheel_Spare_1");
		RuinSpareWheel(car, "Sedan_02_Wheel_Spare_1");
		RuinSpareWheel(car, "Offroad_02_Wheel_Spare_1");

		if(car.GetEngineHealth() > GameConstants.DAMAGE_RUINED_VALUE)
		{
			car.SetHealth("Engine", "Health", GameConstants.DAMAGE_RUINED_VALUE);
			car.SetEngineZoneReceivedHit(true);
		}

		// the vehicle checks these parts' own health, so they are ruined directly rather than
		// through a car damage zone (upstream uses zone names, which not every vehicle defines)
		RuinCarAttachment(car.GetBattery());
		RuinCarAttachment(car.GetInventory().FindAttachment(InventorySlots.GetSlotIdFromString("CarRadiator")));
		RuinCarAttachment(car.GetInventory().FindAttachment(InventorySlots.GetSlotIdFromString("SparkPlug")));
		RuinCarAttachment(car.GetInventory().FindAttachment(InventorySlots.GetSlotIdFromString("GlowPlug")));

		array<EntityAI> carItems = new array<EntityAI>();
		car.GetInventory().EnumerateInventory(InventoryTraversalType.INORDER, carItems);
		for (int j = 0; j < carItems.Count(); j++)
		{
			CarDoor door = CarDoor.Cast(carItems.Get(j));
			if(door)
				door.AddHealth("", "Health", -1000);
		}

		car.Explode(DamageType.EXPLOSION, "Dummy_Heavy");
		dBodyApplyImpulseAt(car, Vector(0, 53, 0), car.GetPosition());
	}

	void RuinCarAttachment(EntityAI part)
	{
		if(part && !part.IsRuined())
			part.SetHealth("", "Health", GameConstants.DAMAGE_RUINED_VALUE);
	}

	void RuinSpareWheel(CarScript car, string slotName)
	{
		RuinCarAttachment(car.GetInventory().FindAttachment(InventorySlots.GetSlotIdFromString(slotName)));
	}

	// Keeps the Y of a point that is clearly above the terrain (roof, upper floor) and snaps
	// anything else to the ground, so waste does not sink into slopes or float (upstream helper).
	static vector GetGroundOrRoofSpawnPos(vector inPos)
	{
		const float ROOF_HEIGHT_THRESHOLD = 1.5;

		float terrainY = GetGame().SurfaceY(inPos[0], inPos[2]);
		if (inPos[1] - terrainY > ROOF_HEIGHT_THRESHOLD)
			return inPos;

		vector snapped = inPos;
		snapped[1] = terrainY;
		return snapped;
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
