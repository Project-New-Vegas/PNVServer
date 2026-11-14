// Server-authoritative quest engine. Lives in PNVServer so it can both read the
// authoritative player data (PnvPlayerDataServer, for XP rewards) and reuse the
// PNV trade helpers (currency / item granting / tier unlocks). Holds quest
// definitions (quests.json) and per-player progress (quest_state.json), grants
// rewards, builds the per-player client view, and pushes view + HUD notifications.
//
// Definitions and progress use the shared DTOs from PNV/3_Game/Quest/QuestData.c.

static const string QUEST_FOLDER = "$profile:ProjectNewVegas/QuestSystem";
static const string QUESTS_FILE  = "$profile:ProjectNewVegas/QuestSystem/quests.json";
// Per-player progress is saved one file per player, mirroring the XP/skill system
// (PNV_SERVER_PLAYER_DATA_FOLDER -> "<id>.json"). Files live here:
static const string QUEST_PLAYER_FOLDER = "$profile:ProjectNewVegas/QuestSystem/PlayerData/";

class QuestServer
{
    private static ref map<string, ref QuestDefJson> s_Defs;
    private static ref map<string, ref QuestPlayerStateJson> s_Players;
    private static bool s_Init = false;

    // ------------------------------------------------------------------ init
    static void EnsureInit()
    {
        if (s_Init)
            return;
        s_Defs = new map<string, ref QuestDefJson>;
        s_Players = new map<string, ref QuestPlayerStateJson>;
        s_Init = true;
        LoadDefs();
        // Player progress is loaded lazily, per player, the first time it is needed.
        Print("[PNV_Quest] Quest engine initialized (" + s_Defs.Count() + " quests).");
    }

    private static void EnsureFolder()
    {
        MakeDirectory("$profile:ProjectNewVegas");
        if (!FileExist(QUEST_FOLDER))
            MakeDirectory(QUEST_FOLDER);
        if (!FileExist(QUEST_PLAYER_FOLDER))
            MakeDirectory(QUEST_PLAYER_FOLDER);
    }

    private static void LoadDefs()
    {
        EnsureFolder();
        if (!FileExist(QUESTS_FILE))
            CreateDefaultQuestsFile();

        QuestBundleJson bundle = new QuestBundleJson();
        string err;
        if (!JsonFileLoader<QuestBundleJson>.LoadFile(QUESTS_FILE, bundle, err))
        {
            Print("[PNV_Quest] quests.json parse error -> " + err);
            return;
        }
        if (!bundle.quests)
            return;
        for (int i = 0; i < bundle.quests.Count(); i++)
        {
            QuestDefJson q = bundle.quests.Get(i);
            if (!q || q.id == "")
                continue;
            s_Defs.Set(q.id, q);
        }
    }

    static QuestDefJson GetDef(string questId)
    {
        EnsureInit();
        if (s_Defs.Contains(questId))
            return s_Defs.Get(questId);
        return null;
    }

    // ------------------------------------------------------------ player state
    static QuestPlayerStateJson GetPlayerState(string uid, bool create)
    {
        EnsureInit();
        if (s_Players.Contains(uid))
            return s_Players.Get(uid);
        // Lazy-load this player's file (like the skill system's LoadPlayerData).
        QuestPlayerStateJson loaded = LoadPlayerFile(uid);
        if (loaded)
        {
            s_Players.Set(uid, loaded);
            return loaded;
        }
        if (!create)
            return null;
        QuestPlayerStateJson st = new QuestPlayerStateJson();
        st.uid = uid;
        s_Players.Set(uid, st);
        return st;
    }

    static QuestProgressJson GetProgress(QuestPlayerStateJson st, string questId, bool create)
    {
        for (int i = 0; i < st.quests.Count(); i++)
        {
            if (st.quests.Get(i).questId == questId)
                return st.quests.Get(i);
        }
        if (!create)
            return null;
        QuestProgressJson p = new QuestProgressJson();
        p.questId = questId;
        st.quests.Insert(p);
        return p;
    }

    // --------------------------------------------------------------- helpers
    static QuestObjectiveJson ObjectiveById(QuestDefJson def, int objIndex)
    {
        for (int i = 0; i < def.objectives.Count(); i++)
        {
            if (def.objectives.Get(i).index == objIndex)
                return def.objectives.Get(i);
        }
        return null;
    }

    static bool IsObjectiveCompleted(QuestProgressJson prog, int objIndex)
    {
        return prog.completedObjectives.Find(objIndex) >= 0;
    }

    static void MarkObjectiveCompleted(QuestProgressJson prog, int objIndex)
    {
        if (prog.completedObjectives.Find(objIndex) < 0)
            prog.completedObjectives.Insert(objIndex);
    }

    // The current mandatory objective (lowest-order incomplete non-optional), or
    // null. Optionals are ignored here so they never become the progression front.
    static QuestObjectiveJson GetCurrentObjective(QuestDefJson def, QuestProgressJson prog)
    {
        int bestOrder = 0;
        bool found = false;
        QuestObjectiveJson best = null;
        for (int i = 0; i < def.objectives.Count(); i++)
        {
            QuestObjectiveJson o = def.objectives.Get(i);
            if (o.optional != 0)
                continue;
            if (IsObjectiveCompleted(prog, o.index))
                continue;
            if (!found || o.order < bestOrder)
            {
                found = true;
                bestOrder = o.order;
                best = o;
            }
        }
        return best;
    }

    static int MandatoryOrder(QuestDefJson def, QuestProgressJson prog)
    {
        QuestObjectiveJson o = GetCurrentObjective(def, prog);
        if (!o)
            return -1;
        return o.order;
    }

    // An objective is "current" (visible + active) if it is not completed and is
    // either a mandatory objective at the current mandatory order, or an optional
    // objective at or before that front - so an unfinished optional never blocks the
    // mandatory chain from advancing or completing.
    static bool IsObjectiveCurrent(QuestDefJson def, QuestProgressJson prog, QuestObjectiveJson o)
    {
        if (IsObjectiveCompleted(prog, o.index))
            return false;
        int mo = MandatoryOrder(def, prog);
        if (mo < 0)
            return false;   // all mandatory objectives done -> quest is complete
        if (o.optional == 0)
            return o.order == mo;
        return o.order <= mo;
    }

    static bool IsQuestComplete(QuestDefJson def, QuestProgressJson prog)
    {
        for (int i = 0; i < def.objectives.Count(); i++)
        {
            QuestObjectiveJson o = def.objectives.Get(i);
            if (o.optional != 0)
                continue;
            if (!IsObjectiveCompleted(prog, o.index))
                return false;
        }
        return true;
    }

    // True if every prerequisite quest of `def` has been COMPLETED by this player
    // (AND semantics). An empty / absent prerequisite list is always satisfied.
    static bool ArePrereqsMet(string uid, QuestDefJson def)
    {
        if (!def.prereqIds || def.prereqIds.Count() == 0)
            return true;
        QuestPlayerStateJson st = GetPlayerState(uid, false);
        for (int i = 0; i < def.prereqIds.Count(); i++)
        {
            string pid = def.prereqIds.Get(i);
            if (pid == "")
                continue;
            if (!st)
                return false;
            QuestProgressJson pp = GetProgress(st, pid, false);
            if (!pp || pp.completed == 0)
                return false;
        }
        return true;
    }

    // Character creation is complete once the player has spent all SPECIAL points.
    // Reads the authoritative server XP/SPECIAL data (we only read, never mutate it).
    static bool IsCharacterFinalized(PlayerBase player)
    {
        if (!player)
            return false;
        PlayerIdentity id = player.GetIdentity();
        if (!id)
            return false;
        PnvServerPlayerData pd = PnvPlayerDataServer.GetInstance().GetPlayerData(id);
        if (!pd || !pd.special)
            return false;
        return pd.special.specialPoints == 0;
    }

    static int KillGet(QuestProgressJson prog, int objIndex, int reqIndex)
    {
        for (int i = 0; i < prog.kills.Count(); i++)
        {
            QuestKillProgressJson k = prog.kills.Get(i);
            if (k.objIndex == objIndex && k.reqIndex == reqIndex)
                return k.count;
        }
        return 0;
    }

    static void KillAdd(QuestProgressJson prog, int objIndex, int reqIndex, int add, int cap)
    {
        for (int i = 0; i < prog.kills.Count(); i++)
        {
            QuestKillProgressJson k = prog.kills.Get(i);
            if (k.objIndex == objIndex && k.reqIndex == reqIndex)
            {
                k.count = k.count + add;
                if (k.count > cap)
                    k.count = cap;
                return;
            }
        }
        QuestKillProgressJson nk = new QuestKillProgressJson();
        nk.objIndex = objIndex;
        nk.reqIndex = reqIndex;
        nk.count = Math.Min(add, cap);
        prog.kills.Insert(nk);
    }

    static bool KillMatches(string target, string killedType)
    {
        if (target == "" || target == "ANY")
            return true;
        if (killedType == target)
            return true;
        return killedType.Contains(target);
    }

    // --------------------------------------------------- server-side formatting
    static string BuildCounterServer(PlayerBase player, QuestObjectiveJson o, QuestProgressJson prog)
    {
        if (o.hideCounter != 0)
            return "";
        string counters = "";
        for (int i = 0; i < o.requirements.Count(); i++)
        {
            QuestRequirementJson req = o.requirements.Get(i);
            if (!req)
                continue;
            if (req.type != QUEST_REQ_ITEM && req.type != QUEST_REQ_KILL)
                continue;
            int cur = 0;
            if (req.type == QUEST_REQ_ITEM)
                cur = TradeMerchantState.CountPlayerItems(player, req.target);
            else
                cur = KillGet(prog, o.index, i);
            if (cur > req.count)
                cur = req.count;
            if (cur < 0)
                cur = 0;
            string seg;
            if (req.label != "")
                seg = req.label + " - " + cur.ToString() + "/" + req.count.ToString();
            else
                seg = cur.ToString() + "/" + req.count.ToString();
            if (counters != "")
                counters = counters + " & ";
            counters = counters + seg;
        }
        return counters;
    }

    static string BuildObjLineServer(PlayerBase player, QuestObjectiveJson o, QuestProgressJson prog)
    {
        string baseText = o.text;
        if (o.optional != 0)
            baseText = "(Optional) " + baseText;   // tag sits before the objective text
        string counter = BuildCounterServer(player, o, prog);
        if (counter != "")
            baseText = baseText + ": " + counter;
        return baseText;
    }

    // All active objective lines (current mandatory + active optionals) for a quest,
    // joined by QUEST_LINE_SEP, in objective order. Sent to the HUD tracker.
    static string BuildCurrentLinesJoined(PlayerBase player, QuestDefJson def, QuestProgressJson prog)
    {
        string joined = "";
        for (int i = 0; i < def.objectives.Count(); i++)
        {
            QuestObjectiveJson o = def.objectives.Get(i);
            if (!IsObjectiveCurrent(def, prog, o))
                continue;
            if (joined != "")
                joined = joined + QUEST_LINE_SEP;
            joined = joined + BuildObjLineServer(player, o, prog);
        }
        return joined;
    }

    // --------------------------------------------------------------- rewards
    // Give a quest item reward. Unlike the trade GiveItem (which returns false without
    // dropping so a failed purchase can be refunded), a quest reward must never vanish:
    // anything that doesn't fit in the player's inventory is spawned on the ground at
    // their feet. Mirrors GiveItem's count-stack handling (ammo piles) otherwise.
    static void GrantItemReward(PlayerBase player, string classname, int count)
    {
        if (!player || classname == "" || count <= 0)
            return;
        int remaining = count;
        int guard = 0;
        while (remaining > 0 && guard < 1000)
        {
            guard++;
            EntityAI e = player.GetInventory().CreateInInventory(classname);
            if (!e)
                e = EntityAI.Cast(GetGame().CreateObjectEx(classname, player.GetPosition(), ECE_PLACE_ON_SURFACE));
            if (!e)
                return;   // couldn't create the item at all - stop
            int put = 1;
            ItemBase ib = ItemBase.Cast(e);
            if (ib && TradeMerchantState.IsCountStack(ib))
            {
                int maxQ = ib.GetQuantityMax();
                if (maxQ < 1)
                    maxQ = 1;
                put = remaining;
                if (put > maxQ)
                    put = maxQ;
                ib.SetQuantity(put);
            }
            remaining -= put;
        }
    }

    static void GrantRewards(PlayerBase player, string uid, array<ref QuestRewardJson> rewards)
    {
        if (!rewards)
            return;
        for (int i = 0; i < rewards.Count(); i++)
        {
            QuestRewardJson r = rewards.Get(i);
            if (!r)
                continue;
            if (r.type == QUEST_REWARD_XP)
            {
                if (r.value > 0)
                    PnvPlayerDataServer.GetInstance().AddXP(player, r.value);   // pops the XP counter on the client
            }
            else if (r.type == QUEST_REWARD_CURRENCY)
            {
                if (r.target != "" && r.value > 0)
                    TradeCurrencyRegistry.PayPlayer(player, r.target, r.value);
            }
            else if (r.type == QUEST_REWARD_ITEM)
            {
                if (r.target != "" && r.value > 0)
                    GrantItemReward(player, r.target, r.value);
            }
            else if (r.type == QUEST_REWARD_TRADE_TIER)
            {
                if (r.target != "")
                    TradeMerchantState.UnlockTier(uid, r.target, r.value);
            }
            else if (r.type == QUEST_REWARD_REVEAL_LOCATION)
            {
                if (r.target != "")
                    PNV_Locations.Reveal(player, r.target);
            }
        }
    }

    // --------------------------------------------------------------- mutations
    static void AcceptQuest(PlayerBase player, PlayerIdentity identity, string uid, string questId)
    {
        QuestDefJson def = GetDef(questId);
        if (!def)
            return;
        if (!ArePrereqsMet(uid, def))
            return;   // prerequisite quest(s) not yet completed - can't accept
        QuestPlayerStateJson st = GetPlayerState(uid, true);
        QuestProgressJson prog = GetProgress(st, questId, false);
        if (prog)
        {
            if (prog.completed != 0 && def.repeatable != 0)
            {
                prog.completed = 0;
                prog.completedObjectives.Clear();
                prog.kills.Clear();
                prog.stage = 0;
            }
            else
            {
                return;   // already accepted (and not a repeatable to reset)
            }
        }
        else
        {
            prog = GetProgress(st, questId, true);
        }

        if (st.trackedId == "")
            st.trackedId = questId;

        SavePlayer(uid);
        SendView(identity, uid);

        // "QUEST STARTED" banner (same style as the completion banner).
        SendNotify(identity, QUEST_NOTIFY_QUEST_STARTED, "Quest started", def.title);
    }

    static void SetTracked(PlayerIdentity identity, string uid, string questId)
    {
        QuestPlayerStateJson st = GetPlayerState(uid, true);
        st.trackedId = questId;
        SavePlayer(uid);
        SendView(identity, uid);
    }

    // Force-complete an objective (used by the dialogue COMPLETE_OBJECTIVE hook).
    static void ForceCompleteObjective(PlayerBase player, PlayerIdentity identity, string uid, string questId, int objIndex)
    {
        QuestDefJson def = GetDef(questId);
        if (!def)
            return;
        QuestPlayerStateJson st = GetPlayerState(uid, false);
        if (!st)
            return;
        QuestProgressJson prog = GetProgress(st, questId, false);
        if (!prog)
            return;   // quest not accepted yet - ignore stray report-back choices
        QuestObjectiveJson o = ObjectiveById(def, objIndex);
        if (!o || IsObjectiveCompleted(prog, objIndex))
            return;
        if (!IsObjectiveCurrent(def, prog, o))
            return;   // can't complete a future/not-yet-active objective via dialogue
        CompleteObjectiveInternal(player, identity, uid, def, prog, o);
    }

    // Verify + complete (used by the client item/location report and kill handler).
    static void TryCompleteObjective(PlayerBase player, PlayerIdentity identity, string uid, string questId, int objIndex)
    {
        QuestDefJson def = GetDef(questId);
        if (!def)
            return;
        QuestPlayerStateJson st = GetPlayerState(uid, false);
        if (!st)
            return;
        QuestProgressJson prog = GetProgress(st, questId, false);
        if (!prog)
            return;
        QuestObjectiveJson o = ObjectiveById(def, objIndex);
        if (!o || IsObjectiveCompleted(prog, objIndex))
            return;
        if (!IsObjectiveCurrent(def, prog, o))
            return;   // don't let a future objective complete out of order
        if (!RequirementsMet(player, o, prog))
            return;
        CompleteObjectiveInternal(player, identity, uid, def, prog, o);
    }

    static bool RequirementsMet(PlayerBase player, QuestObjectiveJson o, QuestProgressJson prog)
    {
        for (int i = 0; i < o.requirements.Count(); i++)
        {
            QuestRequirementJson req = o.requirements.Get(i);
            if (!req)
                continue;
            if (req.type == QUEST_REQ_DIALOGUE)
                return false;   // only dialogue (ForceComplete) can satisfy these
            if (req.type == QUEST_REQ_ITEM)
            {
                if (TradeMerchantState.CountPlayerItems(player, req.target) < req.count)
                    return false;
            }
            else if (req.type == QUEST_REQ_KILL)
            {
                if (KillGet(prog, o.index, i) < req.count)
                    return false;
            }
            else if (req.type == QUEST_REQ_LOCATION)
            {
                if (!IsPlayerNear(player, req.target, req.count))
                    return false;
            }
            else if (req.type == QUEST_REQ_FINALIZED)
            {
                if (!IsCharacterFinalized(player))
                    return false;
            }
        }
        return true;
    }

    static bool ObjectiveHasItemReq(QuestObjectiveJson o)
    {
        for (int i = 0; i < o.requirements.Count(); i++)
        {
            if (o.requirements.Get(i) && o.requirements.Get(i).type == QUEST_REQ_ITEM)
                return true;
        }
        return false;
    }

    // At quest hand-in: settle every completed objective that gathered items. The
    // reward is only paid if the player STILL holds all required items; items flagged
    // consume=1 are then removed ("delivered"), consume=0 items are kept ("found").
    static void SettleItemObjectivesAtHandIn(PlayerBase player, string uid, QuestDefJson def, QuestProgressJson prog)
    {
        for (int oi = 0; oi < def.objectives.Count(); oi++)
        {
            QuestObjectiveJson o = def.objectives.Get(oi);
            if (!IsObjectiveCompleted(prog, o.index) || !ObjectiveHasItemReq(o))
                continue;

            // Require all item requirements to still be present to pay out.
            bool allPresent = true;
            for (int r = 0; r < o.requirements.Count(); r++)
            {
                QuestRequirementJson rq = o.requirements.Get(r);
                if (rq && rq.type == QUEST_REQ_ITEM && TradeMerchantState.CountPlayerItems(player, rq.target) < rq.count)
                {
                    allPresent = false;
                    break;
                }
            }
            if (!allPresent)
                continue;   // didn't bring the items - no reward, nothing removed

            for (int c = 0; c < o.requirements.Count(); c++)
            {
                QuestRequirementJson cq = o.requirements.Get(c);
                if (cq && cq.type == QUEST_REQ_ITEM && cq.consume != 0 && cq.count > 0)
                    TradeMerchantState.RemovePlayerItems(player, cq.target, cq.count);
            }
            GrantRewards(player, uid, o.rewards);
        }
    }

    static bool AllItemReqsHeld(PlayerBase player, QuestObjectiveJson o)
    {
        for (int i = 0; i < o.requirements.Count(); i++)
        {
            QuestRequirementJson req = o.requirements.Get(i);
            if (req && req.type == QUEST_REQ_ITEM && TradeMerchantState.CountPlayerItems(player, req.target) < req.count)
                return false;
        }
        return true;
    }

    static void UncompleteObjective(QuestProgressJson prog, int objIndex)
    {
        int idx = prog.completedObjectives.Find(objIndex);
        if (idx >= 0)
            prog.completedObjectives.RemoveOrdered(idx);
    }

    // At a hand-in attempt, any completed item objective whose items the player no
    // longer holds reverts to incomplete. A mandatory deliver objective then blocks
    // the quest from completing (until the items are re-acquired); an optional one
    // simply won't pay. Returns true if anything reverted.
    static bool RevertUnbackedItemObjectives(PlayerBase player, QuestDefJson def, QuestProgressJson prog)
    {
        bool reverted = false;
        for (int i = 0; i < def.objectives.Count(); i++)
        {
            QuestObjectiveJson o = def.objectives.Get(i);
            if (!IsObjectiveCompleted(prog, o.index) || !ObjectiveHasItemReq(o))
                continue;
            if (!AllItemReqsHeld(player, o))
            {
                UncompleteObjective(prog, o.index);
                reverted = true;
            }
        }
        return reverted;
    }

    // Client reports that a completed item objective's items are gone. Re-verify
    // authoritatively and, if truly missing, revert the objective to incomplete (and
    // push the updated view) - so a dropped deliverable un-completes live, not just at
    // hand-in. Skips quests already finished.
    static void RevertObjectiveIfUnbacked(PlayerBase player, PlayerIdentity identity, string uid, string questId, int objIndex)
    {
        QuestDefJson def = GetDef(questId);
        if (!def)
            return;
        QuestPlayerStateJson st = GetPlayerState(uid, false);
        if (!st)
            return;
        QuestProgressJson prog = GetProgress(st, questId, false);
        if (!prog || prog.completed != 0)
            return;
        QuestObjectiveJson o = ObjectiveById(def, objIndex);
        if (!o || !ObjectiveHasItemReq(o) || !IsObjectiveCompleted(prog, objIndex))
            return;
        if (AllItemReqsHeld(player, o))
            return;   // still held - server is authoritative, no revert
        UncompleteObjective(prog, objIndex);
        SavePlayer(uid);
        SendView(identity, uid);
        // Fade the tracker in to show the objective went back to in-progress.
        if (st.trackedId == questId)
            SendNotify(identity, QUEST_NOTIFY_TRACKER_UPDATE, "", BuildCurrentLinesJoined(player, def, prog));
    }

    static void CompleteObjectiveInternal(PlayerBase player, PlayerIdentity identity, string uid, QuestDefJson def, QuestProgressJson prog, QuestObjectiveJson o)
    {
        if (IsObjectiveCompleted(prog, o.index))
            return;
        MarkObjectiveCompleted(prog, o.index);
        // Non-item objectives pay immediately; item objectives' rewards (and item
        // consumption) are deferred to quest hand-in, settled below.
        if (!ObjectiveHasItemReq(o))
            GrantRewards(player, uid, o.rewards);

        string completedText = o.text;
        if (o.optional != 0)
            completedText = "(Optional) " + completedText;

        bool questDone = IsQuestComplete(def, prog);
        if (questDone)
        {
            // Re-validate gathered items at hand-in: an item objective whose items are
            // gone reverts to incomplete. A mandatory deliver then blocks completion
            // (the client ticker re-drives it once the items are re-acquired).
            RevertUnbackedItemObjectives(player, def, prog);
            questDone = IsQuestComplete(def, prog);
        }
        if (questDone)
        {
            prog.completed = 1;
            SettleItemObjectivesAtHandIn(player, uid, def, prog);   // consume + pay gathered items
            GrantRewards(player, uid, def.rewards);
            SendNotify(identity, QUEST_NOTIFY_QUEST_DONE, "Quest completed", def.title);
        }
        else
        {
            // line2 = all remaining active objectives (next mandatory + any optionals).
            SendNotify(identity, QUEST_NOTIFY_OBJECTIVE_DONE, "COMPLETED: " + completedText, BuildCurrentLinesJoined(player, def, prog));
        }

        SavePlayer(uid);
        SendView(identity, uid);
    }

    // Dialogue "advance to stage": complete every non-optional objective whose
    // order is below `stage`, then reveal the rest.
    static void AdvanceStage(PlayerBase player, PlayerIdentity identity, string uid, string questId, int stage)
    {
        QuestDefJson def = GetDef(questId);
        if (!def)
            return;
        QuestPlayerStateJson st = GetPlayerState(uid, true);
        QuestProgressJson prog = GetProgress(st, questId, true);
        prog.stage = stage;
        for (int i = 0; i < def.objectives.Count(); i++)
        {
            QuestObjectiveJson o = def.objectives.Get(i);
            if (o.optional != 0)
                continue;
            if (o.order < stage && !IsObjectiveCompleted(prog, o.index))
                CompleteObjectiveInternal(player, identity, uid, def, prog, o);
        }
        SavePlayer(uid);   // persist the stage even if no objective changed
        SendView(identity, uid);
    }

    // A creature died to this player: bump matching kill requirements on each
    // accepted quest's current objective, then try to complete.
    static void OnCreatureKilled(PlayerBase player, PlayerIdentity identity, string uid, string killedType)
    {
        QuestPlayerStateJson st = GetPlayerState(uid, false);
        if (!st)
            return;
        bool changed = false;
        for (int qi = 0; qi < st.quests.Count(); qi++)
        {
            QuestProgressJson prog = st.quests.Get(qi);
            if (prog.completed != 0)
                continue;
            QuestDefJson def = GetDef(prog.questId);
            if (!def)
                continue;
            // Count for every current objective (mandatory + any active optionals).
            bool questChanged = false;
            bool anyCompleted = false;
            for (int oj = 0; oj < def.objectives.Count(); oj++)
            {
                QuestObjectiveJson cur = def.objectives.Get(oj);
                if (!IsObjectiveCurrent(def, prog, cur))
                    continue;
                bool objChanged = false;
                for (int ri = 0; ri < cur.requirements.Count(); ri++)
                {
                    QuestRequirementJson req = cur.requirements.Get(ri);
                    if (!req || req.type != QUEST_REQ_KILL)
                        continue;
                    if (!KillMatches(req.target, killedType))
                        continue;
                    if (KillGet(prog, cur.index, ri) >= req.count)
                        continue;
                    KillAdd(prog, cur.index, ri, 1, req.count);
                    objChanged = true;
                    changed = true;
                    questChanged = true;
                }
                if (objChanged)
                {
                    TryCompleteObjective(player, identity, uid, prog.questId, cur.index);
                    if (IsObjectiveCompleted(prog, cur.index))
                        anyCompleted = true;
                }
            }
            // One tracker update per quest with the full active set. Suppressed when an
            // objective completed this kill (OBJECTIVE_DONE already refreshed the tracker).
            if (questChanged && !anyCompleted && prog.completed == 0 && st.trackedId == prog.questId)
                SendNotify(identity, QUEST_NOTIFY_TRACKER_UPDATE, "", BuildCurrentLinesJoined(player, def, prog));
        }
        if (changed)
        {
            SavePlayer(uid);
            SendView(identity, uid);
        }
    }

    static void WipePlayer(PlayerIdentity identity, string uid)
    {
        EnsureInit();
        // Overwrite this player's file with an empty state (clears active + history).
        QuestPlayerStateJson empty = new QuestPlayerStateJson();
        empty.uid = uid;
        s_Players.Set(uid, empty);
        SavePlayer(uid);
        if (identity)
            SendView(identity, uid);   // pushes an empty view
    }

    static bool IsPlayerNear(PlayerBase player, string posStr, float radius)
    {
        if (!player)
            return false;
        float tx = 0, tz = 0;
        // "loc:<id>": a place from Locations/locations.json; count 0 = that location's own radius
        if (posStr.IndexOf("loc:") == 0)
        {
            PNV_LocationJson loc = PNV_Locations.FromTarget(posStr);
            if (!loc)
                return false;
            vector lp = PNV_Locations.Pos(loc);
            if (radius <= 0)
                radius = loc.radius;
            vector here = player.GetPosition();
            float ldx = here[0] - lp[0];
            float ldz = here[2] - lp[2];
            return Math.Sqrt(ldx * ldx + ldz * ldz) <= radius;
        }
        TStringArray parts = new TStringArray;
        posStr.Split(" ", parts);
        if (parts.Count() >= 3)
        {
            tx = parts.Get(0).ToFloat();
            tz = parts.Get(2).ToFloat();
        }
        else if (parts.Count() == 2)
        {
            tx = parts.Get(0).ToFloat();
            tz = parts.Get(1).ToFloat();
        }
        vector me = player.GetPosition();
        float dx = me[0] - tx;
        float dz = me[2] - tz;
        return Math.Sqrt(dx * dx + dz * dz) <= radius;
    }

    // ----------------------------------------------------------------- view
    static string BuildViewJson(PlayerBase player, string uid)
    {
        EnsureInit();
        QuestViewJson view = new QuestViewJson();

        // Prerequisite-locked quests, computed regardless of whether this player has any
        // progress yet, so the client can hide the dialogue choices that would offer them.
        for (int li = 0; li < s_Defs.Count(); li++)
        {
            QuestDefJson ld = s_Defs.GetElement(li);
            if (ld && !ArePrereqsMet(uid, ld))
                view.lockedQuests.Insert(ld.id);
        }

        QuestPlayerStateJson st = GetPlayerState(uid, false);
        if (!st)
        {
            string emptyStr;
            string emptyErr;
            JsonFileLoader<QuestViewJson>.MakeData(view, emptyStr, emptyErr);
            return emptyStr;
        }
        view.trackedId = st.trackedId;

        for (int qi = 0; qi < st.quests.Count(); qi++)
        {
            QuestProgressJson prog = st.quests.Get(qi);
            QuestDefJson def = GetDef(prog.questId);
            if (!def)
                continue;

            QuestViewQuestJson vq = new QuestViewQuestJson();
            vq.id = def.id;
            vq.title = def.title;
            vq.giver = def.giver;
            if (st.trackedId == def.id)
                vq.tracked = 1;
            vq.completed = prog.completed;

            bool questCompleted = (prog.completed != 0);
            for (int oi = 0; oi < def.objectives.Count(); oi++)
            {
                QuestObjectiveJson o = def.objectives.Get(oi);
                bool done = IsObjectiveCompleted(prog, o.index);
                bool current = IsObjectiveCurrent(def, prog, o);
                // Active quests show done + current (future hidden). A completed quest
                // shows ALL its objectives - completed ones and any never-finished ones
                // (e.g. skipped optionals), so the menu can list them all in dim green.
                if (!questCompleted && !done && !current)
                    continue;

                QuestViewObjJson vo = new QuestViewObjJson();
                vo.index = o.index;
                vo.order = o.order;
                vo.text = o.text;
                vo.optional = o.optional;
                vo.hideCounter = o.hideCounter;
                if (done) vo.completed = 1;
                if (current) vo.current = 1;

                for (int ri = 0; ri < o.requirements.Count(); ri++)
                {
                    QuestRequirementJson req = o.requirements.Get(ri);
                    if (!req)
                        continue;
                    QuestViewReqJson vr = new QuestViewReqJson();
                    vr.type = req.type;
                    vr.target = req.target;
                    vr.label = req.label;
                    vr.count = req.count;
                    // the client measures LOCATION objectives itself and has no location list: give it the place's
                    // coordinates (and its radius when count is 0)
                    if (req.type == QUEST_REQ_LOCATION)
                    {
                        PNV_LocationJson vloc = PNV_Locations.FromTarget(req.target);
                        if (vloc)
                        {
                            vector vp = PNV_Locations.Pos(vloc);
                            float vx = vp[0];
                            float vz = vp[2];
                            vr.target = vx.ToString() + " " + vz.ToString();
                            if (vr.count <= 0)
                            {
                                int vradius = vloc.radius;
                                vr.count = vradius;
                            }
                        }
                    }
                    if (req.type == QUEST_REQ_KILL)
                        vr.progress = KillGet(prog, o.index, ri);
                    vo.requirements.Insert(vr);
                }
                vq.objectives.Insert(vo);
            }
            view.quests.Insert(vq);
        }

        string outStr;
        string err;
        if (!JsonFileLoader<QuestViewJson>.MakeData(view, outStr, err))
        {
            Print("[PNV_Quest] Failed to serialize quest view -> " + err);
            return "";
        }
        return outStr;
    }

    // -------------------------------------------------------------- transport
    static void SendView(PlayerIdentity identity, string uid)
    {
        if (!identity)
            return;
        PlayerBase player = PlayerBase.Cast(identity.GetPlayer());
        string json = BuildViewJson(player, uid);
        int len = json.Length();

        const int CHUNK = 500;
        int total = len / CHUNK;
        if (len % CHUNK != 0)
            total = total + 1;
        if (total == 0)
            total = 1;

        int pos = 0;
        int i = 0;
        while (i < total)
        {
            int take = CHUNK;
            if (len - pos < take)
                take = len - pos;
            string chunk = "";
            if (take > 0)
                chunk = json.Substring(pos, take);
            GetRPCManager().SendRPC("PNV_Quest", "RPCQuestViewChunk", new Param3<int, int, string>(i, total, chunk), true, identity);
            pos = pos + take;
            i = i + 1;
        }
    }

    static void SendNotify(PlayerIdentity identity, int kind, string line1, string line2)
    {
        if (!identity)
            return;
        GetRPCManager().SendRPC("PNV_Quest", "RPCQuestNotify", new Param3<int, string, string>(kind, line1, line2), true, identity);
    }

    // --------------------------------------------------------------- persist
    // One file per player: $profile/ProjectNewVegas/QuestSystem/PlayerData/<id>.json
    static string PlayerFilePath(string uid)
    {
        return QUEST_PLAYER_FOLDER + uid + ".json";
    }

    static void SavePlayer(string uid)
    {
        EnsureFolder();
        QuestPlayerStateJson st = GetPlayerState(uid, true);
        if (!st)
            return;
        string err;
        if (!JsonFileLoader<QuestPlayerStateJson>.SaveFile(PlayerFilePath(uid), st, err))
            Print("[PNV_Quest] Failed saving quest state for " + uid + " -> " + err);
    }

    private static QuestPlayerStateJson LoadPlayerFile(string uid)
    {
        string path = PlayerFilePath(uid);
        if (!FileExist(path))
            return null;
        QuestPlayerStateJson st = new QuestPlayerStateJson();
        string err;
        if (!JsonFileLoader<QuestPlayerStateJson>.LoadFile(path, st, err))
        {
            Print("[PNV_Quest] quest file parse error for " + uid + " -> " + err);
            return null;
        }
        if (st.uid == "")
            st.uid = uid;
        return st;
    }

    // ---------------------------------------------------- default sample file
    private static void CreateDefaultQuestsFile()
    {
        QuestBundleJson bundle = new QuestBundleJson();
        bundle.quests.Insert(BuildSampleQuest());
        // The opening questline the shipped story NPCs give (Doc Mitchell, Sunny Smiles).
        QuestDefJson q;
        QuestObjectiveJson o;

        q = new QuestDefJson();
        q.id = "ain_that_a_kick";
        q.title = "Ain't That a Kick in the Head";
        q.giver = "Doc Mitchell";
        q.repeatable = 0;
        o = new QuestObjectiveJson();
        o.index = 0; o.order = 0; o.optional = 0; o.hideCounter = 1;
        o.text = "Speak with Doc Mitchell.";
        o.requirements.Insert(MakeReq(QUEST_REQ_DIALOGUE, "", "", 1, 0));
        q.objectives.Insert(o);
        o = new QuestObjectiveJson();
        o.index = 1; o.order = 1; o.optional = 0; o.hideCounter = 1;
        o.text = "Complete the Vit-o-Matic Vigor Tester.";
        o.requirements.Insert(MakeReq(QUEST_REQ_FINALIZED, "", "", 1, 0));
        q.objectives.Insert(o);
        o = new QuestObjectiveJson();
        o.index = 2; o.order = 2; o.optional = 0; o.hideCounter = 1;
        o.text = "Discuss the results with Doc Mitchell.";
        o.requirements.Insert(MakeReq(QUEST_REQ_DIALOGUE, "", "", 1, 0));
        q.objectives.Insert(o);
        o = new QuestObjectiveJson();
        o.index = 3; o.order = 3; o.optional = 0; o.hideCounter = 1;
        o.text = "Collect your belongings.";
        o.requirements.Insert(MakeReq(QUEST_REQ_DIALOGUE, "", "", 1, 0));
        o.rewards.Insert(MakeReward(QUEST_REWARD_ITEM, "PNV_Uniforms_Vault_PipBoy", 1));
        o.rewards.Insert(MakeReward(QUEST_REWARD_ITEM, "PNV_Uniforms_Vault_Jacket_21", 1));
        o.rewards.Insert(MakeReward(QUEST_REWARD_ITEM, "PNV_Uniforms_Vault_Pants", 1));
        o.rewards.Insert(MakeReward(QUEST_REWARD_ITEM, "PNV_Uniforms_Vault_Boots", 1));
        q.objectives.Insert(o);
        o = new QuestObjectiveJson();
        o.index = 4; o.order = 4; o.optional = 0; o.hideCounter = 1;
        o.text = "Head out and find your bearings in Goodsprings.";
        o.requirements.Insert(MakeReq(QUEST_REQ_DIALOGUE, "", "", 1, 0));
        q.objectives.Insert(o);
        q.rewards.Insert(MakeReward(QUEST_REWARD_XP, "", 100));
        bundle.quests.Insert(q);

        q = new QuestDefJson();
        q.id = "back_in_the_saddle";
        q.title = "Back in the Saddle";
        q.giver = "Sunny Smiles";
        q.repeatable = 0;
        q.prereqIds.Insert("ain_that_a_kick");
        o = new QuestObjectiveJson();
        o.index = 0; o.order = 0; o.optional = 0; o.hideCounter = 1;
        o.text = "Talk to Sunny Smiles.";
        o.requirements.Insert(MakeReq(QUEST_REQ_DIALOGUE, "", "", 1, 0));
        o.rewards.Insert(MakeReward(QUEST_REWARD_ITEM, "PNV_Weapons_Firearms_Rifle_CowboyRepeater", 1));
        o.rewards.Insert(MakeReward(QUEST_REWARD_ITEM, "Ammo_357", 2));
        q.objectives.Insert(o);
        o = new QuestObjectiveJson();
        o.index = 1; o.order = 1; o.optional = 0; o.hideCounter = 0;
        o.text = "Kill 3 ghouls of any kind.";
        o.requirements.Insert(MakeReq(QUEST_REQ_KILL, "PNV_Animals_FeralGhoul", "Ghouls", 3, 0));
        q.objectives.Insert(o);
        o = new QuestObjectiveJson();
        o.index = 2; o.order = 2; o.optional = 0; o.hideCounter = 1;
        o.text = "Report back to Sunny Smiles.";
        o.requirements.Insert(MakeReq(QUEST_REQ_DIALOGUE, "", "", 1, 0));
        q.objectives.Insert(o);
        q.rewards.Insert(MakeReward(QUEST_REWARD_XP, "", 150));
        q.rewards.Insert(MakeReward(QUEST_REWARD_CURRENCY, "WASTELAND", 100));
        bundle.quests.Insert(q);

        string err;
        if (!JsonFileLoader<QuestBundleJson>.SaveFile(QUESTS_FILE, bundle, err))
            Print("[PNV_Quest] FAILED writing default quests file -> " + err);
        else
            Print("[PNV_Quest] Wrote default quests file: " + QUESTS_FILE);
    }

    // Default quest, offered by the General Trader. Accepting it (a dialogue choice)
    // starts it; finishing it unlocks the General Trader's tier-1 stock. Exercises
    // kill / item / location triggers and XP / currency / item / trade-tier rewards
    // with no second dialogue step required.
    private static QuestDefJson BuildSampleQuest()
    {
        QuestDefJson q = new QuestDefJson();
        q.id = "supply_run";
        q.title = "Supply Run";
        q.giver = "General Trader";
        q.repeatable = 0;

        // 0 (mandatory): clear out creatures.
        QuestObjectiveJson o0 = new QuestObjectiveJson();
        o0.index = 0; o0.order = 0; o0.text = "Clear the infected near the trading post.";
        o0.requirements.Insert(MakeReq(QUEST_REQ_KILL, "ANY", "", 3));
        o0.rewards.Insert(MakeReward(QUEST_REWARD_XP, "", 75));
        q.objectives.Insert(o0);

        // 1 (mandatory, same front as o0): gather rags and hand them in at the trader.
        QuestObjectiveJson o1 = new QuestObjectiveJson();
        o1.index = 1; o1.order = 0; o1.text = "Bring back rags for the trader.";
        o1.requirements.Insert(MakeReq(QUEST_REQ_ITEM, "Rag", "Rags", 3, 1));   // consume=1: handed to the trader
        o1.rewards.Insert(MakeReward(QUEST_REWARD_CURRENCY, "WASTELAND", 50));
        q.objectives.Insert(o1);

        // 2 (mandatory): report back to the trader (completed by a dialogue choice
        // that only works once this is the current objective).
        QuestObjectiveJson o2 = new QuestObjectiveJson();
        o2.index = 2; o2.order = 1; o2.text = "Report back to the General Trader.";
        o2.requirements.Insert(MakeReq(QUEST_REQ_DIALOGUE, "", "", 1));
        q.objectives.Insert(o2);

        // Completion rewards (granted together): XP + an item + the tier-1 unlock.
        q.rewards.Insert(MakeReward(QUEST_REWARD_XP, "", 200));
        q.rewards.Insert(MakeReward(QUEST_REWARD_ITEM, "Canteen", 1));
        q.rewards.Insert(MakeReward(QUEST_REWARD_TRADE_TIER, "trader_general", 1));
        return q;
    }

    private static QuestRequirementJson MakeReq(int type, string target, string label, int count, int consume = 0)
    {
        QuestRequirementJson r = new QuestRequirementJson();
        r.type = type; r.target = target; r.label = label; r.count = count; r.consume = consume;
        return r;
    }

    private static QuestRewardJson MakeReward(int type, string target, int value)
    {
        QuestRewardJson r = new QuestRewardJson();
        r.type = type; r.target = target; r.value = value;
        return r;
    }
}
