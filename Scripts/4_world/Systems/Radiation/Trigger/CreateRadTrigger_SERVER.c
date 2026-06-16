class RadiationZone
{
	protected static ref RadiationZone Instance;
	ref array<RadTrigger> RadTriggers = new array<RadTrigger>;
	ref array<ref array<RadExternalParticle>> ExternalEFXArray = new array<ref array<RadExternalParticle>>();

	void CreateCircumferenceParticles(vector center, float radiusP)
	{
		vector centerPosition = center;
		float radius = radiusP;
		RadExternalParticle part;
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
				part = RadExternalParticle.Cast(GetGame().CreateObjectEx("RadExternalParticle", particlePosition, ECE_NOPERSISTENCY_WORLD));
				localArray.Insert(part);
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
			part = RadExternalParticle.Cast(GetGame().CreateObjectEx("RadExternalParticle", particlePosition, ECE_NOPERSISTENCY_WORLD));
			localArray.Insert(part);
		}

		ExternalEFXArray.Insert( localArray );
	}
	
	
	static RadiationZone GetInstance()
	{
		if (!Instance)
        {
            Instance = new RadiationZone();
        }
		return Instance;
	}
	
	static void ClearInstance()
	{
		Instance = null;
	}
	
	void RadiationZone()
    {
		//Print("RadiationZone started!");

		RadiationTriggerConfig config = GetDayZGame().GetNYRadiationConfig();
		
 		RadTrigger trigger;
		vector mins, maxs;
		float radius,height;
		string posrot, pos, rot;
		TStringArray loc;
        float	intensityMin ;
        float	intensityMax ;    
        bool	randomizeIntensityL;
        bool	randomizerSpawnL ; 
        float	randomizerChanceL ; 
		float   intensityMinL;
		float	intensityMaxL;
		PNV_RadOre radWaste;

		

		for ( int i=0; i < config.m_RadiationTrigger.Count(); i++)
		{
			
			posrot = config.m_RadiationTrigger.Get(i).radiationCenter;
			loc = new TStringArray;
			posrot.Split( "|", loc );
			pos = loc.Get(0);
			rot = loc.Get(1);
			randomizerSpawnL    = config.m_RadiationTrigger.Get(i).randomizerSpawn;
 			randomizerChanceL   = config.m_RadiationTrigger.Get(i).randomizerChance;
			mins	= config.m_RadiationTrigger.Get(i).triggerMins.ToVector();
			maxs	= config.m_RadiationTrigger.Get(i).triggerMaxs.ToVector();
 			radius  = config.m_RadiationTrigger.Get(i).triggerRadius;
			height  = config.m_RadiationTrigger.Get(i).triggerHeight;
			randomizeIntensityL = config.m_RadiationTrigger.Get(i).randomizeIntensity;
			intensityMinL		= config.m_RadiationTrigger.Get(i).intensityMin;
			intensityMaxL		= config.m_RadiationTrigger.Get(i).intensityMax;
			float maxVal;
			float maxVal2;
			float final;

			if (!rot)
			{
				pos = config.m_RadiationTrigger.Get(i).radiationCenter;
				rot = "0 0 0";
			}

			//CREATE TRIGGER BASED ON PERCENTAGE
			if(randomizerSpawnL == true)
			{
				if( randomizerChanceL/100 >= Math.RandomFloat01() )
				{	
					trigger = RadTrigger.Cast(GetGame().CreateObject("RadTrigger", pos.ToVector()));
					trigger.SetOrientation(rot.ToVector());

					if(config.m_RadiationTrigger.Get(i).cleanable == true)
					{
						radWaste = PNV_RadOre.Cast( GetGame().CreateObjectEx( "PNV_RadOre", pos.ToVector(), ECE_NOPERSISTENCY_WORLD ) ); 
						radWaste.SetAssoZone(i);
						Print("Rad Associato:  "+ radWaste.associatedRadZone );
					}


					if (radius == 0)
					{
						trigger.SetExtents(mins, maxs);

						maxVal  = Math.AbsFloat(vector.Distance(mins, "0 0 0"));
						maxVal2 =  Math.AbsFloat(vector.Distance(maxs, "0 0 0"));
						final = Math.Max(maxVal,maxVal2);

						trigger.SetRadius(final);
					}
 					else
					{
						trigger.SetCollisionCylinder(radius, height);
						trigger.SetRadius(radius);
					}

					//        Applying Attributes to the trigger
					trigger.SetTriggerName(			config.m_RadiationTrigger.Get(i).name						);
 					trigger.SetCleanable(			config.m_RadiationTrigger.Get(i).cleanable					);
 					trigger.SetWholeOrScaled(		config.m_RadiationTrigger.Get(i).wholeOrScaled				);
					trigger.SetPercentageApplied(	config.m_RadiationTrigger.Get(i).percentageAppliedOutToIn   );
					trigger.SetCenter(pos.ToVector());
					trigger.SetProtection();
					//         SET RADIATION QUANTITY           // 
						if(randomizeIntensityL == true)
						{
							trigger.SetRadiationQty( Math.RandomFloatInclusive(intensityMinL,intensityMaxL));
						}
						else
							trigger.SetRadiationQty(intensityMaxL);
					//-----------------------------------------------//
					//---------------------------------//
			
					if(GetNYRadConfig().enableParticlesRadZones)
					{
						float particleRadius = radius;	// Enforce Script has no ternary operator
						if(radius == 0)
							particleRadius = final;
						CreateCircumferenceParticles(pos.ToVector(), particleRadius);
					}

					RadTriggers.Insert(trigger);
					Print("Radiation Zone % :  "+ trigger.GetTriggerName() + " at " + pos );
					Print("Radiation Zone % QTY:  "+ trigger.GetRadiationQty() );

				}
			}
			else
			{
					trigger = RadTrigger.Cast(GetGame().CreateObject("RadTrigger", pos.ToVector()));
					trigger.SetOrientation(rot.ToVector());

					if(config.m_RadiationTrigger.Get(i).cleanable == true)
					{
						radWaste = PNV_RadOre.Cast( GetGame().CreateObjectEx( "PNV_RadOre", pos.ToVector(), ECE_NOPERSISTENCY_WORLD ) );   // togliere on surface e lasciare libero
						radWaste.SetAssoZone(i);
						Print("Rad Associato:  "+ radWaste.associatedRadZone );
					}


					if (radius == 0)
					{
						trigger.SetExtents(mins, maxs);

						maxVal  = Math.AbsFloat(vector.Distance(mins, "0 0 0"));
						maxVal2 =  Math.AbsFloat(vector.Distance(maxs, "0 0 0"));
						final = Math.Max(maxVal,maxVal2);

						trigger.SetRadius(final);
					}
 					else
					{
						trigger.SetCollisionCylinder(radius, height);
						trigger.SetRadius(radius);
					}

					//        Applying Attributes to the trigger
					trigger.SetTriggerName(			config.m_RadiationTrigger.Get(i).name						);
 					trigger.SetCleanable(			config.m_RadiationTrigger.Get(i).cleanable					);
 					trigger.SetWholeOrScaled(		config.m_RadiationTrigger.Get(i).wholeOrScaled				);
					trigger.SetPercentageApplied(	config.m_RadiationTrigger.Get(i).percentageAppliedOutToIn   );
					trigger.SetCenter(pos.ToVector());
					trigger.SetProtection();
					
					//         SET RADIATION QUANTITY           // 
						if(randomizeIntensityL == true)
						{
							trigger.SetRadiationQty( Math.RandomFloatInclusive(intensityMinL,intensityMaxL));
						}
						else
							trigger.SetRadiationQty(intensityMaxL);
 					//---------------------------------//
					
					

					if(GetNYRadConfig().enableParticlesRadZones)
					{
						float particleRadius2 = radius;	// Enforce Script has no ternary operator
						if(radius == 0)
							particleRadius2 = final;
						CreateCircumferenceParticles(pos.ToVector(), particleRadius2);
					}

					RadTriggers.Insert(trigger);
					Print("Radiation Zone 100 :  "+ trigger.GetTriggerName() + " at " + pos );
					Print("Radiation Zone 100% QTY:  "+ trigger.GetRadiationQty() );
			}
		}
	}
};