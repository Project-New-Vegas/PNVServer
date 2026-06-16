// Bomb-event radiation zone.
// DESIGN: extends our RadTrigger so bomb zones reuse PNV's existing protection/damage model
// (percentage-based, hardcoded filter coverage). Upstream shipped a ~870-line parallel
// BombTrigger built on its filter-JSON + subtractive model; porting that verbatim would
// introduce a second, inconsistent protection system, so we inherit ours instead.
// Configured by CreateBombTrigger via the inherited setters (SetRadiationQty/SetCenter/etc.).
class BombTrigger extends RadTrigger
{
};
