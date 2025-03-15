modded class NYRad_AntiRadPillsMdfr: ModifierBase
{
	override void OnReconnect(PlayerBase player)
	{
		OnActivate(player);
	}
	
	override void OnActivate(PlayerBase player)
	{
		player.IncreaseHealingsCount();
	}
	
	override void OnDeactivate(PlayerBase player)
	{	
		player.DecreaseHealingsCount();
	}
	
	override void OnTick(PlayerBase player, float deltaT)
	{
 		player.GetRadHandler().GetRadStat().Add(-GetNYRadConfig().AntiRadiationQTYPerTick);
 	}
};

modded class NYRad_ShieldRadPillsMdfr: ModifierBase
{
    override void OnReconnect(PlayerBase player)
	{
		OnActivate(player);
	}
	
	override void OnActivate(PlayerBase player)
	{
		player.IncreaseHealingsCount();
	}
	
	override void OnDeactivate(PlayerBase player)
	{	
		player.DecreaseHealingsCount();
	}
};