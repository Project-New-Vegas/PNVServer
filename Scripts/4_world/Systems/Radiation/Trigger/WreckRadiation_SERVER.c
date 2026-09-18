// Server half of the wreck radiation feature: turns a map wreck listed in WreckRadiation.json
// into a PNV RadTrigger (our percentage protection model, like every other zone). Called ten
// seconds after the wreck initialises, once per wreck. Wreck zones are not cleanable and are
// kept apart from RadiationZone.RadTriggers, whose indices belong to the buryable zone waste.
modded class PNV_WreckRadiationHook
{
	ref array<RadTrigger> m_WreckTriggers = new array<RadTrigger>;

	override void Setup(EntityAI wreck)
	{
		if (!GetGame().IsServer() || !wreck)
			return;

		WreckRadiationConfig config = GetDayZGame().GetNYWreckRadiationConfig();
		if (!config)
		{
			Print("[PNV Radiation] WreckRadiation.json not loaded yet, wreck " + wreck.GetType() + " skipped");
			return;
		}

		for (int i = 0; i < config.m_RadiationWreckTrigger.Count(); i++)
		{
			WreckRadiationTrigger entry = config.m_RadiationWreckTrigger.Get(i);
			if (!entry || entry.wreckClass == "" || !wreck.IsKindOf(entry.wreckClass))
				continue;

			// the first matching row decides; randomizerSpawn % of these wrecks are radioactive
			if (entry.randomizerSpawn > 0 && Math.RandomFloat01() <= entry.randomizerSpawn / 100)
				CreateWreckTrigger(wreck, entry);

			return;
		}
	}

	void CreateWreckTrigger(EntityAI wreck, WreckRadiationTrigger entry)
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
