// Exposes the protected engine health so the bombing blast (BombingZone.DestroyCarParts) can
// tell whether the engine still needs ruining. Ported from NY_RadiationMod (car.c).
modded class CarScript
{
	float GetEngineHealth()
	{
		return m_EngineHealth;
	}
}
