// =============================================================
// Fallout Sneak Skill
// -------------------------------------------------------------
// Server-authoritative. AI creatures (infected AND animals) sense the
// player through two server-side channels, and the Sneak skill reduces
// both:
//   1) Vision  - AITargetCallbacksPlayer.GetMaxVisionRangeModifier()
//                scales how far AI can see this player.
//   2) Hearing - every movement sound routes through
//                DayZPlayerImplement.AddNoise() (server-side for AI).
//
// Effective Sneak = Sneak + 2*Agility + ceil(Luck/2), capped at 100
// (PnvServerPlayerData.GetSneakSkill()), so Agility and Luck feed in too.
//
// Speed gating (decided design): the skill bonus only applies while the
// player moves at walk pace or slower (idle / walk, in ANY stance).
// Running, sprinting and crouch-running get no skill bonus - just
// vanilla detection. Stance still feeds the vanilla coefficients
// underneath; the Sneak reduction stacks on top of them.
// =============================================================

class PnvSneakConfig
{
    // Max fraction the creature vision range is reduced at Sneak 100.
    // 0.5 mirrors Fallout 3's fSneakSkillMult intent: strong but not invisible.
    static const float MAX_VISION_REDUCTION = 0.5;

    // Max fraction footstep/movement noise strength is reduced at Sneak 100.
    static const float MAX_NOISE_REDUCTION  = 0.5;

    // True if the player's current movement speed qualifies for the sneak bonus
    // (idle or walk, any stance). Run / sprint / crouch-run do not qualify.
    static bool IsStealthSpeed(PlayerBase player)
    {
        HumanMovementState state = new HumanMovementState();
        player.GetMovementState(state);

        return state.m_iMovement == DayZPlayerConstants.MOVEMENTIDX_IDLE || state.m_iMovement == DayZPlayerConstants.MOVEMENTIDX_WALK;
    }

    // Returns a multiplier in (0..1]. 1.0 = no reduction, lower = stealthier.
    // Reaches (1 - maxReduction) at effective Sneak 100. Returns 1.0 (no effect)
    // when the player has no identity/data or is moving too fast to sneak.
    static float GetStealthMultiplier(PlayerBase player, float maxReduction)
    {
        if (!player)
            return 1.0;

        PlayerIdentity identity = player.GetIdentity();
        if (!identity)
            return 1.0;

        if (!IsStealthSpeed(player))
            return 1.0;

        PnvServerPlayerData data = PnvPlayerDataServer.GetInstance().GetPlayerData(identity);
        if (!data)
            return 1.0;

        float sneak = data.GetSneakSkill();                 // 0..100
        float reduction = (sneak / 100.0) * maxReduction;   // 0..maxReduction
        return 1.0 - reduction;
    }
}

// -------------------------------------------------------------
// 1 + 2) Vision reduction + speed gating
//   Lowers the max vision range modifier the AI uses for this player.
//   Covers infected and animals alike (both query this callback).
//   The callback is created server-side only (PlayerBase sets it on
//   INSTANCETYPE_SERVER), so this never runs on the client.
// -------------------------------------------------------------
modded class AITargetCallbacksPlayer
{
    // Our own player reference. The vanilla m_Player is private and is not
    // visible from a modded subclass, so we capture it ourselves. The base
    // constructor still runs first (initializing m_Player etc.); this modded
    // constructor runs afterwards with the same argument.
    protected PlayerBase m_PnvSneakPlayer;

    void AITargetCallbacksPlayer(PlayerBase pPlayer)
    {
        m_PnvSneakPlayer = pPlayer;
    }

    override float GetMaxVisionRangeModifier(EntityAI pApplicant)
    {
        float mod = super.GetMaxVisionRangeModifier(pApplicant);
        mod *= PnvSneakConfig.GetStealthMultiplier(m_PnvSneakPlayer, PnvSneakConfig.MAX_VISION_REDUCTION);
        return mod;
    }
}

// -------------------------------------------------------------
// 3) Footstep / movement noise reduction
//   Every player movement sound reported to the AI noise system passes
//   through AddNoise (inherited from DayZPlayerImplement, called inside a
//   server guard for footsteps). We scale the strength multiplier down by
//   the Sneak skill, using the same speed gate.
// -------------------------------------------------------------
modded class PlayerBase
{
    override void AddNoise(NoiseParams noisePar, float noiseMultiplier = 1.0)
    {
        if (GetGame().IsServer())
            noiseMultiplier *= PnvSneakConfig.GetStealthMultiplier(this, PnvSneakConfig.MAX_NOISE_REDUCTION);

        super.AddNoise(noisePar, noiseMultiplier);
    }
}
