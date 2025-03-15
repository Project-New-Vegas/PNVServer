modded class ActionCheckRadSelf: ActionContinuousBase
{
	override void OnFinishProgressServer( ActionData action_data )
	{	
		action_data.m_Player.SetInnerRadServer(action_data.m_Player.GetRadHandler().GetRadStat().Get() );
 	}
};

modded class ActionCheckRadTarget: ActionContinuousBase
{
	
	override void OnFinishProgressServer( ActionData action_data )
	{	
		PlayerBase ntarget = PlayerBase.Cast( action_data.m_Target.GetObject() );
		ntarget.SetInnerRadServer(ntarget.GetRadHandler().GetRadStat().Get() );
 	}
};