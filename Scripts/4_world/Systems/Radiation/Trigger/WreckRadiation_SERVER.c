// Server half of the wreck radiation feature: turns map objects listed in WreckRadiation.json
// into PNV RadTriggers (our percentage protection model, like every other zone).
//
// Discovery is a one-time sweep of the whole map at server start: the world is walked in 1 km
// cells, a few cells per frame, and every static object found is offered to Setup(). That is
// what makes the file purely data-driven - any class name works, no script class needed. Objects
// that spawn later (helicopter crash sites) reach Setup() through the EEInit hook instead; the
// m_Handled map stops an object from being rolled twice (cells overlap, and a crash site may
// already exist when the sweep passes). Wreck zones are not cleanable and are kept apart from
// RadiationZone.RadTriggers, whose indices belong to the buryable zone waste.
modded class PNV_WreckRadiationHook
{
	static const float SWEEP_CELL = 1000;			// metres per sweep cell
	static const int   SWEEP_CELLS_PER_STEP = 6;	// cells per frame while sweeping

	ref array<RadTrigger>	m_WreckTriggers = new array<RadTrigger>;
	ref map<Object, bool>	m_Handled = new map<Object, bool>;

	protected bool	m_SweepRunning = false;
	protected int	m_SweepCellsX = 0;
	protected int	m_SweepIndex = 0;
	protected int	m_SweepSeen = 0;

	// called from MissionServer.OnInit once WreckRadiation.json is loaded
	void StartSweep()
	{
		if (!GetGame().IsServer() || m_SweepRunning)
			return;

		WreckRadiationConfig config = GetDayZGame().GetNYWreckRadiationConfig();
		if (!config || !HasActiveRows(config))
		{
			Print("[PNV Radiation] WreckRadiation.json has no active row (chance above 0), map sweep skipped");
			return;
		}

		float worldSize = GetGame().GetWorld().GetWorldSize();
		if (worldSize <= 0)
			worldSize = 15360;

		m_SweepCellsX = Math.Ceil(worldSize / SWEEP_CELL);
		m_SweepIndex = 0;
		m_SweepSeen = 0;
		m_SweepRunning = true;
		Print("[PNV Radiation] wreck sweep: " + (m_SweepCellsX * m_SweepCellsX) + " cells over " + worldSize + " m");
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(SweepStep, 100, false);
	}

	bool HasActiveRows(WreckRadiationConfig config)
	{
		for (int i = 0; i < config.m_RadiationWreckTrigger.Count(); i++)
		{
			WreckRadiationTrigger entry = config.m_RadiationWreckTrigger.Get(i);
			if (entry && entry.wreckClass != "" && entry.randomizerSpawn > 0)
				return true;
		}

		return false;
	}

	void SweepStep()
	{
		int total = m_SweepCellsX * m_SweepCellsX;
		int done = 0;
		float half = SWEEP_CELL / 2;
		float reach = half * 1.5;	// a sphere that covers the cell's square (half * 1.414) with margin

		array<Object> objects = new array<Object>;
		array<CargoBase> cargos = new array<CargoBase>;

		while (m_SweepIndex < total && done < SWEEP_CELLS_PER_STEP)
		{
			int cx = m_SweepIndex % m_SweepCellsX;
			int cz = m_SweepIndex / m_SweepCellsX;
			vector center = Vector(cx * SWEEP_CELL + half, 0, cz * SWEEP_CELL + half);
			center[1] = GetGame().SurfaceY(center[0], center[2]);

			objects.Clear();
			cargos.Clear();
			GetGame().GetObjectsAtPosition3D(center, reach, objects, cargos);

			for (int i = 0; i < objects.Count(); i++)
			{
				m_SweepSeen++;
				Setup(objects.Get(i));
			}

			m_SweepIndex++;
			done++;
		}

		if (m_SweepIndex < total)
		{
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(SweepStep, 50, false);
			return;
		}

		m_SweepRunning = false;
		Print("[PNV Radiation] wreck sweep done: " + m_SweepSeen + " objects seen, " + m_WreckTriggers.Count() + " radiation zones created");
	}

	override void Setup(Object wreck)
	{
		if (!GetGame().IsServer() || !wreck)
			return;

		if (m_Handled.Contains(wreck))
			return;

		// only static map objects qualify: items, players, vehicles and creatures never do,
		// whatever class the file names
		if (wreck.IsInherited(ItemBase) || wreck.IsInherited(Man) || wreck.IsInherited(Transport) || wreck.IsInherited(DayZCreatureAI))
			return;

		WreckRadiationConfig config = GetDayZGame().GetNYWreckRadiationConfig();
		if (!config)
		{
			Print("[PNV Radiation] WreckRadiation.json not loaded yet, " + wreck.GetType() + " skipped");
			return;
		}

		for (int i = 0; i < config.m_RadiationWreckTrigger.Count(); i++)
		{
			WreckRadiationTrigger entry = config.m_RadiationWreckTrigger.Get(i);
			if (!entry || entry.wreckClass == "" || !wreck.IsKindOf(entry.wreckClass))
				continue;

			// the first matching row decides; randomizerSpawn % of these objects are radioactive
			m_Handled.Insert(wreck, true);
			if (entry.randomizerSpawn > 0 && Math.RandomFloat01() <= entry.randomizerSpawn / 100)
				CreateWreckTrigger(wreck, entry);

			return;
		}
	}

	void CreateWreckTrigger(Object wreck, WreckRadiationTrigger entry)
	{
		vector center = wreck.GetPosition();
		float radius = entry.triggerRadius;
		float jitter = Math.AbsFloat(entry.triggerOffset);

		RadTrigger trigger = RadTrigger.Cast(GetGame().CreateObject("RadTrigger", center));
		if (!trigger)
			return;

		trigger.SetOrientation(wreck.GetOrientation());

		if (radius <= 0)
		{
			vector mins = entry.triggerMins.ToVector();
			vector maxs = entry.triggerMaxs.ToVector();
			mins[0] = mins[0] + Math.RandomFloatInclusive(-jitter, 0);
			mins[1] = mins[1] + Math.RandomFloatInclusive(-jitter, 0);
			mins[2] = mins[2] + Math.RandomFloatInclusive(-jitter, 0);
			maxs[0] = maxs[0] + Math.RandomFloatInclusive(0, jitter);
			maxs[1] = maxs[1] + Math.RandomFloatInclusive(0, jitter);
			maxs[2] = maxs[2] + Math.RandomFloatInclusive(0, jitter);
			trigger.SetExtents(mins, maxs);

			float cornerA = vector.Distance(mins, "0 0 0");
			float cornerB = vector.Distance(maxs, "0 0 0");
			radius = Math.Max(cornerA, cornerB);
			trigger.SetRadius(radius);
		}
		else
		{
			radius = radius + Math.RandomFloatInclusive(-jitter, jitter);
			if (radius < 1)
				radius = 1;

			trigger.SetCollisionCylinder(radius, entry.triggerHeight);
			trigger.SetRadius(radius);
		}

		trigger.SetTriggerName(entry.name);
		trigger.SetCleanable(false);
		trigger.SetEntryCloud(false); // wreck field: screen effect only, no bomb cloud / blur (same as creature fields)
		trigger.SetWholeOrScaled(entry.wholeOrScaled);
		trigger.SetPercentageApplied(entry.percentageAppliedOutToIn);
		trigger.SetCenter(center);
		trigger.SetProtection();

		if (entry.randomizeIntensity)
			trigger.SetRadiationQty(Math.RandomFloatInclusive(entry.intensityMin, entry.intensityMax));
		else
			trigger.SetRadiationQty(entry.intensityMax);

		if (GetNYRadConfig().enableParticlesRadZones)
			RadiationZone.GetInstance().CreateCircumferenceParticles(center, radius);

		m_WreckTriggers.Insert(trigger);
		Print("[PNV Radiation] wreck zone '" + entry.name + "' on " + wreck.GetType() + " at " + center + " QTY:" + trigger.GetRadiationQty() + " R:" + radius);
	}
};
