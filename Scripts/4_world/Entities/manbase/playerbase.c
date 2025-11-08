modded class PlayerBase
{
  override void OnConnect()
  {
          super.OnConnect();
          if(GetGame().IsServer())
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(LoadPNVValues, 5000, false);
          
  }

  void LoadPNVValues()
  {
    PnvServerPlayerData playerData = PnvPlayerDataServer.GetInstance().GetPlayerData(this.GetIdentity());
    if (playerData)
    {
      PnvServerSkillData     currentSkillData = playerData.skills;
      PnvServerSpecialData currentSpecialData = playerData.special;
      int fValue = Math.Min(currentSkillData.Lockpicking + (2 * currentSpecialData.perception) + Math.Ceil(currentSpecialData.luck / 2.0), 100);
      SetSkillPickLockPatchServer(fValue);
      int eValue = Math.Min(currentSkillData.Explosives + (2 * currentSpecialData.perception) + Math.Ceil(currentSpecialData.luck / 2.0), 100);
      SetSkillExplosivesPatchServer(eValue);
      int rValue = Math.Min(currentSkillData.Repair + (2 * currentSpecialData.intelligence) + Math.Ceil(currentSpecialData.luck / 2.0), 100);
      SetSkillRepairPatchServer(rValue);
    }
  }
};