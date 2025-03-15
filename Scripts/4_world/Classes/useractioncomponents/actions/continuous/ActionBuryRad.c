modded class ActionBuryRad: ActionContinuousBase
{	
	 
	override void OnFinishProgressServer(ActionData action_data)
	{	
		Object targetObject = action_data.m_Target.GetObject();
		PNV_RadOre cumulo = PNV_RadOre.Cast(targetObject);

		if(cumulo)
		{
			// Inizializza trigger in variabile
			RadTrigger trigg = RadiationZone.GetInstance().RadTriggers.Get(cumulo.associatedRadZone);
			//GetGame().ChatPlayer("Trigger Associato al numero: "+RadiationZone.GetInstance().RadTriggers.Get(cumulo.associatedRadZone).ToString() );			

			//Cancella trigger
			trigg.DeleteSafe();
			//GetGame().ChatPlayer("PRE : "+trigg.ToString() );
			//g_Game.ObjectDelete(trigg);				
			//GetGame().ChatPlayer("POST? : "+trigg.ToString() );


			//Cancella Cumulo
			cumulo.DeleteSafe();
			//RadiationZone.GetInstance().RadTriggers.RemoveOrdered(cumulo.associatedRadZone);
			
			//GetGame().ChatPlayer("Lista RADZONE: "+RadiationZone.GetInstance().RadTriggers.Get(cumulo.associatedRadZone).ToString() );
 		}
		//add damage to tool
		action_data.m_MainItem.DecreaseHealth( UADamageApplied.DISMANTLE, false );
	}
};
