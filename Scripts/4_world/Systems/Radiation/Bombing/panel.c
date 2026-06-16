// Server behaviour for the nuclear-strike launch action: validates the keycard + bombing state,
// then opens the panel UI for the player. Ported from NY_RadiationMod (panel.c).

modded class ActionLaunchNuclearStrike
{
	override void OnStartServer(ActionData action_data)
	{
		PNV_NuclearPanel nuclearPanel = PNV_NuclearPanel.Cast(action_data.m_Target.GetObject());

		if(nuclearPanel)
		{
			EntityAI kCard = nuclearPanel.FindAttachmentBySlotName("NukeKeyCard");

			if( kCard && !kCard.IsRuined() )
			{
				if(GetGame().IsServer() )
				{
					if(!GetDayZGame().m_MandaAllarmeBombing && !GetDayZGame().m_EventoSwitchOnBombing && !GetDayZGame().m_StandbyCheckBombing && !GetDayZGame().bombingNuclearPanelRequest && !GetDayZGame().bombingNuclearRequestCONFIRMED )
					{
						GetDayZGame().bombingNuclearPanelRequest = true;
						GetGame().RPCSingleParam(action_data.m_Player, APRI_PANNELLO, NULL, true, action_data.m_Player.GetIdentity() );
						action_data.m_Player.SetActivePanel(nuclearPanel);
					}
					else
					{
						GetGame().RPCSingleParam(nuclearPanel, SUONO_PANNELLO_NO, NULL, true, NULL);
						action_data.m_Player.SetActivePanel(null);
					}
				}
			}
			else
			{
				GetGame().RPCSingleParam(nuclearPanel, SUONO_PANNELLO_NO, NULL, true, NULL);
				action_data.m_Player.SetActivePanel(null);
			}
		}
	}
}
