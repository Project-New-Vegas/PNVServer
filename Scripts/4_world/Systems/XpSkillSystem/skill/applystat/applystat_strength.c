modded class StaminaHandler
{
	protected float 						m_PlayerLoad;
	protected float 						m_Stamina;
	protected float 						m_StaminaSynced;
	protected float 						m_StaminaCap;
	protected float 						m_StaminaDelta;
	protected float							m_StaminaDepletion;
	protected float 						m_StaminaDepletionMultiplier;
	protected float 						m_StaminaRecoveryMultiplier;
	protected float 						m_Time;
	
	protected ref HumanMovementState		m_State;
	protected PlayerBase					m_Player;
	
	// source taken from DayZ scripts > 4_World > classes > staminahandler.c

	void Update(float deltaT, int pCurrentCommandID)
	{
		if (m_Player)
		{
			bool isServerOrSingleplayer = GetGame().IsServer() || !GetGame().IsMultiplayer();
			// Calculates actual max stamina based on player's load
			if (isServerOrSingleplayer)
			{
				float baseMaxStamina = CfgGameplayHandler.GetStaminaMax();
				float playerLoad = m_Player.GetPlayerLoad();

				// --- Get player strength safely ---
				PlayerIdentity identity = m_Player.GetIdentity();
				int pnv_str = 0;
				if (identity)
					pnv_str = PnvPlayerDataServer.GetInstance().GetPlayerData(identity).special.strength;

				// --- Load penalty scaling ---
				float loadPenaltyFactor = 1.0 - pnv_str * 0.0667;  // 0→1.0, 10→0.333
				loadPenaltyFactor = Math.Clamp(loadPenaltyFactor, 0.333, 1.0);

				// --- Vanilla constants ---
				const float STAMINA_WEIGHT_LIMIT_THRESHOLD = 6000.0;  // full stamina below this
				const float STAMINA_MAX_CAP_WEIGHT = 24000.0;         // minimum stamina above this

				// --- Compute load effect between thresholds ---
				float loadEffect = 0.0;
				if (playerLoad > STAMINA_WEIGHT_LIMIT_THRESHOLD)
				{
					loadEffect = (playerLoad - STAMINA_WEIGHT_LIMIT_THRESHOLD) / (STAMINA_MAX_CAP_WEIGHT - STAMINA_WEIGHT_LIMIT_THRESHOLD);
				}
				loadEffect = Math.Clamp(loadEffect, 0.0, 1.0);

				// --- Final stamina cap ---
				m_StaminaCap = baseMaxStamina * (1.0 - loadEffect * loadPenaltyFactor);
			}


			
			// Calculates stamina gain/loss based on movement and load
			m_Player.GetMovementState(m_State);

			switch (m_State.m_CommandTypeId)
			{
				case DayZPlayerConstants.COMMANDID_MOVE:
					StaminaProcessor_Move(m_State);
					break;
				case DayZPlayerConstants.COMMANDID_LADDER:
					StaminaProcessor_Ladder(m_State);
					break;
				case DayZPlayerConstants.COMMANDID_SWIM:
					StaminaProcessor_Swimming(m_State);
					break;
				case DayZPlayerConstants.COMMANDID_FALL:	//! processed on event
				case DayZPlayerConstants.COMMANDID_MELEE2:  //! processed on event
				case DayZPlayerConstants.COMMANDID_CLIMB:	//! processed on event
					break;
				default:
					if (!m_IsInCooldown)
					{
						m_StaminaDelta = GameConstants.STAMINA_GAIN_IDLE_PER_SEC;
					}
					break;
			}
			
			m_Stamina = Math.Max(0, Math.Min((m_Stamina + m_StaminaDelta * deltaT), m_StaminaCap));
			m_Stamina -= m_StaminaDepletion; 
			m_Stamina = Math.Max(0, m_Stamina); 

			if (isServerOrSingleplayer)
			{
				m_Player.GetStatStamina().Set(m_Stamina);
				m_Time += deltaT;
				
				if (m_Time >= GameConstants.STAMINA_SYNC_RATE)
				{
					m_Time = 0;
					SetStamina(m_Stamina);
				}
			}

			#ifndef SERVER
			m_Player.SetStamina(m_StaminaSynced, m_StaminaCap);
			#endif

			ApplyExhaustion();
			CheckStaminaState();

			m_StaminaDelta = 0;
			m_StaminaDepletion = 0; // resets depletion modifier
			
		}
	}
}
