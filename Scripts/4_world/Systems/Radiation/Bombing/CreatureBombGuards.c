// Nuclear-blast creature guards (Decision 4: blasts kill mundane creatures, but exempt
// radiation-empowered ones). The bomb-zone manager's kill loop calls IsInTrapBombZombie()/
// IsInTrapBombAnimal(); returning true = exempt (not damaged).
//
// Base: a creature is spared only if it's under a roof/building (same idea as player IsInTrapBomb).
// Rad-empowered creatures override to always return true.
//
// NOTE: only the radiation-empowered creatures are exempted here. Glowing Ones
// (PNV_Animals_FeralGhoul_GlowingOne) and Radroaches (PNV_Animals_Radroach_Base) are infected
// (ZombieBase) -> IsInTrapBombZombie(). Glowing Rad Scorpions are also infected
// (PNV_Animals_RadScorpion_Base: ZombieMaleBase) -> IsInTrapBombZombie(). The irradiated Yao Guai is
// an animal (PNV_Animals_YaoGuai_Base: AnimalBase) -> IsInTrapBombAnimal(). The mundane (non-glowing /
// non-irradiated) scorpions and Yao Guai are NOT exempted, so blasts still kill them.

modded class ZombieBase
{
	bool IsInTrapBombZombie()
	{
		float hitFraction;
		bool  underRoof;
		vector hitPosition, hitNormal;
		vector begPos = this.GetPosition();
		vector endPos = begPos + "0 25 0";
		Object hitObject;

		PhxInteractionLayers hit_BOMB = PhxInteractionLayers.BUILDING | PhxInteractionLayers.ITEM_LARGE | PhxInteractionLayers.FENCE | PhxInteractionLayers.VEHICLE;

		if(DayZPhysics.RayCastBullet(begPos, endPos, hit_BOMB, null, hitObject, hitPosition, hitNormal, hitFraction))
		{
			if(hitObject && !hitObject.IsInherited(TreeSoft) && !hitObject.IsInherited(TreeHard) && !hitObject.IsInherited(ChristmasTree) )
			{
				if( hitObject.IsInherited(House) || hitObject.IsInherited(BuildingBase) || hitObject.IsInherited(BaseBuildingBase) || hitObject.IsInherited(TentBase) || hitObject.IsInherited(Transport) )
					underRoof = true;
			}
		}

		return underRoof;
	}
};

modded class AnimalBase
{
	bool IsInTrapBombAnimal()
	{
		float hitFraction;
		bool  underRoof;
		vector hitPosition, hitNormal;
		vector begPos = this.GetPosition();
		vector endPos = begPos + "0 25 0";
		Object hitObject;

		PhxInteractionLayers hit_BOMB = PhxInteractionLayers.BUILDING | PhxInteractionLayers.ITEM_LARGE | PhxInteractionLayers.FENCE | PhxInteractionLayers.VEHICLE;

		if(DayZPhysics.RayCastBullet(begPos, endPos, hit_BOMB, null, hitObject, hitPosition, hitNormal, hitFraction))
		{
			if(hitObject && !hitObject.IsInherited(TreeSoft) && !hitObject.IsInherited(TreeHard) && !hitObject.IsInherited(ChristmasTree) )
			{
				if( hitObject.IsInherited(House) || hitObject.IsInherited(BuildingBase) || hitObject.IsInherited(BaseBuildingBase) || hitObject.IsInherited(TentBase) || hitObject.IsInherited(Transport) )
					underRoof = true;
			}
		}

		return underRoof;
	}
};

// --- Radiation-empowered creatures: immune to nuclear blasts ---
modded class PNV_Animals_FeralGhoul_GlowingOne
{
	override bool IsInTrapBombZombie() { return true; }
};

modded class PNV_Animals_Radroach_Base
{
	override bool IsInTrapBombZombie() { return true; }
};

// Glowing Rad Scorpions (infected / ZombieMaleBase). Three size variants, each extends the base directly.
modded class PNV_Animals_RadScorpionGlowing_Large
{
	override bool IsInTrapBombZombie() { return true; }
};

modded class PNV_Animals_RadScorpionGlowing_Medium
{
	override bool IsInTrapBombZombie() { return true; }
};

modded class PNV_Animals_RadScorpionGlowing_Small
{
	override bool IsInTrapBombZombie() { return true; }
};

// Irradiated Yao Guai (animal / AnimalBase).
modded class PNV_Animals_YaoGuai_Irradiated
{
	override bool IsInTrapBombAnimal() { return true; }
};
