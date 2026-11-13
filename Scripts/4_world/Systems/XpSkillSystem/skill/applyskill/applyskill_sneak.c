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
// Speed gating: the Sneak bonus (both vision and noise) applies at any
// speed EXCEPT sprint (idle / walk / jog / crouch-run). Sprinting gets no
// bonus - vanilla detection only. Stance still feeds the vanilla
// coefficients underneath; the Sneak reduction stacks on top of them.
// =============================================================

class PnvSneakConfig
{
    // Max fraction the creature vision range is reduced at Sneak 100.
    // 0.5 mirrors Fallout 3's fSneakSkillMult intent: strong but not invisible.
    static const float MAX_VISION_REDUCTION = 0.5;

    // Max fraction footstep/movement noise strength is reduced at Sneak 100.
    static const float MAX_NOISE_REDUCTION  = 0.5;

    // Stealth Boy (PlayerBase.PNV_IsStealthed): what is left of the creature vision
    // range while the field is up. Stacks with Sneak; on top of that a cloaked
    // player is not a valid AI target at all (PlayerBase.CanBeTargetedByAI).
    static const float STEALTH_BOY_VISION = 0.1;

    // Sneak bonus speeds: anything except sprint.
    static bool IsStealthSpeed(int moveIdx)
    {
        return moveIdx != DayZPlayerConstants.MOVEMENTIDX_SPRINT;
    }

    static int GetMoveIdx(PlayerBase player)
    {
        HumanMovementState state = new HumanMovementState();
        player.GetMovementState(state);
        return state.m_iMovement;
    }

    // Gated sneak reduction multiplier. 1.0 = no reduction, lower = stealthier.
    // Reaches (1 - maxReduction) at effective Sneak 100. Returns 1.0 (no effect)
    // when the player has no identity/data or is sprinting.
    static float GetGatedMultiplier(PlayerBase player, float maxReduction)
    {
        if (!player)
            return 1.0;

        if (!IsStealthSpeed(GetMoveIdx(player)) && !PNV_PerkAccess.Get().Has(player, "SilentRunning"))
            return 1.0;

        PlayerIdentity identity = player.GetIdentity();
        if (!identity)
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
// 1 + 2) Vision reduction + speed gating  (covers infected and animals)
//   Lowers the max vision range modifier the AI uses for this player.
//   The callback is created server-side only (PlayerBase sets it on
//   INSTANCETYPE_SERVER), so this never runs on the client.
// -------------------------------------------------------------
modded class AITargetCallbacksPlayer
{
    // Our own player reference. The vanilla m_Player is private and is not
    // visible from a modded subclass, so we capture it ourselves. The base
    // constructor still runs first; this modded one runs afterwards.
    protected PlayerBase m_PnvSneakPlayer;

    void AITargetCallbacksPlayer(PlayerBase pPlayer)
    {
        m_PnvSneakPlayer = pPlayer;
    }

    override float GetMaxVisionRangeModifier(EntityAI pApplicant)
    {
        float mod = super.GetMaxVisionRangeModifier(pApplicant);
        mod *= PnvSneakConfig.GetGatedMultiplier(m_PnvSneakPlayer, PnvSneakConfig.MAX_VISION_REDUCTION);
        if (m_PnvSneakPlayer && m_PnvSneakPlayer.PNV_IsStealthed())
            mod *= PnvSneakConfig.STEALTH_BOY_VISION;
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
            noiseMultiplier *= PnvSneakConfig.GetGatedMultiplier(this, PnvSneakConfig.MAX_NOISE_REDUCTION);

        super.AddNoise(noisePar, noiseMultiplier);
    }
}
