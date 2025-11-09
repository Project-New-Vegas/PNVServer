modded class RadTrigger
{
    override float GetResistencePercent(PlayerIdentity playerIdentity)
    {
        PnvServerPlayerData playerData = PnvPlayerDataServer.GetInstance().GetPlayerData(playerIdentity); 
        int resistencePercent = (playerData.special.endurance - 1 )* 4;
        return resistencePercent;
    }
}