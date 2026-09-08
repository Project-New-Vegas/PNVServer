modded class PlayerBase
{
    override void EEKilled(Object killer)
    {
        super.EEKilled(killer);

        if (!GetGame().IsServer())
        {
            return;
        }

        // check config flag before resetting player data
        if (!PnvServerConfig.GetConfig().resetOnDeathEnabled)
        {
            return;
        }

        // Admin-spawned survivor bots are PlayerBase, so this hook fires on their
        // death too. Without this test the bot's death reached ResetPlayerData and
        // wiped a live player's level, skills and SPECIAL while they were still
        // alive - reported as "killed an NPC, hit level 2, lost everything".
        if (!PnvServerPlayerCheck.IsRealPlayer(this))
        {
            // Log the identity this entity claimed. If a bot ever reports a live
            // player's id, this line names them and proves the guard earned its
            // keep; if it reports nothing, the bot simply had no identity.
            string claimedId = "<none>";
            PlayerIdentity claimed = GetIdentity();
            if (claimed)
            {
                claimedId = claimed.GetId();
            }

            string skipMsg = "Death reset skipped for " + GetType();
            skipMsg = skipMsg + " (not a client-controlled character). It claimed identity: " + claimedId;
            PnvServerSkillSystemLogger.Log(skipMsg);
            return;
        }

        PnvPlayerDataServer.GetInstance().ResetPlayerData(this);
    }
}
