modded class PlayerBase
{
  override void OnConnect()
  {
    super.OnConnect();
    if(GetGame().IsServer())
      GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(LoadPNVValues, 5000, false);
  }

  protected float m_PNV_PatchTimer;

  // Solar Powered / Night Person change PER and INT at dusk and dawn, so the synced skills follow
  override void OnScheduledTick(float deltaTime)
  {
    super.OnScheduledTick(deltaTime);
    if (!GetGame().IsServer())
      return;
    m_PNV_PatchTimer += deltaTime;
    if (m_PNV_PatchTimer < 60)
      return;
    m_PNV_PatchTimer = 0;
    if (PNV_PerkAccess.Get().Has(this, "NightPerson") || PNV_PerkAccess.Get().Has(this, "SolarPowered"))
      LoadPNVValues();
  }

  void LoadPNVValues()
  {
    PnvServerPlayerData playerData = PnvPlayerDataServer.GetInstance().GetPlayerData(this.GetIdentity());
    PnvPlayerDataServer.GetInstance().RefreshPatchedSkills(this, playerData);
  }
};