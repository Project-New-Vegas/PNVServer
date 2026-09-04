// Server-authoritative Caravan minigame (player vs computer).
//
// One CaravanSession per seated player. The player's deck is built from every
// playing card in their inventory (loose cards and cards inside deck boxes) and a
// random subset is drawn as the caravan deck (min 30, max maxPlayerDeck). The
// opponent is described in $profile:ProjectNewVegas/Caravan/opponents.json (name,
// difficulty 1..3, deck, ante range). Antes are taken in caps via the trade currency
// registry and paid back double on a win. Win/loss/net totals persist per player.

static const string CARAVAN_PROFILE_FOLDER = "$profile:ProjectNewVegas/Caravan";
static const string CARAVAN_OPPONENTS_FILE = "$profile:ProjectNewVegas/Caravan/opponents.json";
static const string CARAVAN_PLAYER_FOLDER = "$profile:ProjectNewVegas/Caravan/PlayerData/";

class CaravanOpponentJson
{
    string id = "";
    string name = "";
    int difficulty = 2;          // 1 numerals only, 2 + Jacks/Kings, 3 everything
    string deckSkin = "TheTops"; // artwork of a generated deck
    int deckSize = 0;            // 0 = same size as the player's deck
    int ante = 0;                // default stake in caps (0 = free game)
    int minAnte = 0;             // if maxAnte > 0 the dialogue may request an ante in [minAnte, maxAnte]
    int maxAnte = 0;
    int opponentFirst = 1;       // 1 = the NPC opens (as in Fallout: New Vegas)
    ref array<string> deck = new array<string>;   // optional explicit deck (card item class names)
}

class CaravanConfigJson
{
    int minPlayerCards = 30;     // rule card: a caravan deck has at least 30 cards
    int maxPlayerDeck = 54;      // random subset size cap
    int aiDelayMs = 1500;        // thinking time of the computer opponent
    int npcRange = 6;            // max distance (m) to the NPC you are playing
    string currencyFamily = "WASTELAND";
    ref array<ref CaravanOpponentJson> opponents = new array<ref CaravanOpponentJson>;
}

class CaravanStatsJson
{
    string uid = "";
    int netTotal = 0;
    int wins = 0;
    int losses = 0;
}

class CaravanSession
{
    PlayerBase player;
    PlayerIdentity identity;
    string uid;
    ref CaravanGame game;
    ref CaravanOpponentJson opp;
    ref CaravanStatsJson stats;
    int ante;
    int seq;
    bool settled;
    bool aiPending;
}

class CaravanServer
{
    private static ref CaravanConfigJson s_Config;
    private static ref map<string, ref CaravanSession> s_Sessions;

    // ----- init / config ---------------------------------------------------------

    static void EnsureInit()
    {
        if (s_Config)
            return;
        s_Sessions = new map<string, ref CaravanSession>;
        MakeDirectory("$profile:ProjectNewVegas");
        MakeDirectory(CARAVAN_PROFILE_FOLDER);
        MakeDirectory(CARAVAN_PLAYER_FOLDER);

        s_Config = new CaravanConfigJson();
        string err;
        if (FileExist(CARAVAN_OPPONENTS_FILE))
        {
            if (!JsonFileLoader<CaravanConfigJson>.LoadFile(CARAVAN_OPPONENTS_FILE, s_Config, err))
            {
                Print("[PNV_Caravan] opponents.json parse error -> " + err + " (using defaults)");
                s_Config = new CaravanConfigJson();
                BuildDefaultOpponents(s_Config);
            }
        }
        else
        {
            BuildDefaultOpponents(s_Config);
            if (!JsonFileLoader<CaravanConfigJson>.SaveFile(CARAVAN_OPPONENTS_FILE, s_Config, err))
                Print("[PNV_Caravan] Failed to write default opponents.json -> " + err);
        }
        if (s_Config.minPlayerCards < CRV_START_MOVES)
            s_Config.minPlayerCards = CRV_START_MOVES;
        if (s_Config.maxPlayerDeck < s_Config.minPlayerCards)
            s_Config.maxPlayerDeck = s_Config.minPlayerCards;
        Print("[PNV_Caravan] Loaded " + s_Config.opponents.Count() + " opponents.");
    }

    // Adds "count" cards of a rank, cycling through the suits (Jokers alternate 1/2).
    private static void AddCards(array<string> deck, int skin, int rank, int count)
    {
        for (int i = 0; i < count; i++)
        {
            int suit = i % 4;
            if (rank == CRV_RANK_JOKER)
                suit = i % 2;
            deck.Insert(CaravanCards.ToClassName(CaravanCards.Make(skin, rank, suit)));
        }
    }

    private static void BuildDefaultOpponents(CaravanConfigJson cfg)
    {
        // Practice dealer: reached from any deck box, plays for free.
        CaravanOpponentJson practice = new CaravanOpponentJson();
        practice.id = "practice";
        practice.name = "House Dealer";
        practice.difficulty = 2;
        practice.deckSkin = "Standard";
        cfg.opponents.Insert(practice);

        // Ringo - the 34 card starter deck he plays with in Fallout: New Vegas
        // (3x2, 2x3, 4x4, 4x6, 2x7, 3x8, 4x9, 1x10, 1J, 2Q, 1K, 2A, 1 Joker; all Tops).
        CaravanOpponentJson ringo = new CaravanOpponentJson();
        ringo.id = "ringo";
        ringo.name = "Ringo";
        ringo.difficulty = 2;
        ringo.deckSkin = "TheTops";
        ringo.ante = 100;
        ringo.minAnte = 50;
        ringo.maxAnte = 230;
        AddCards(ringo.deck, CRV_SKIN_THETOPS, 1, 3);
        AddCards(ringo.deck, CRV_SKIN_THETOPS, 2, 2);
        AddCards(ringo.deck, CRV_SKIN_THETOPS, 3, 4);
        AddCards(ringo.deck, CRV_SKIN_THETOPS, 5, 4);
        AddCards(ringo.deck, CRV_SKIN_THETOPS, 6, 2);
        AddCards(ringo.deck, CRV_SKIN_THETOPS, 7, 3);
        AddCards(ringo.deck, CRV_SKIN_THETOPS, 8, 4);
        AddCards(ringo.deck, CRV_SKIN_THETOPS, 9, 1);
        AddCards(ringo.deck, CRV_SKIN_THETOPS, CRV_RANK_JACK, 1);
        AddCards(ringo.deck, CRV_SKIN_THETOPS, CRV_RANK_QUEEN, 2);
        AddCards(ringo.deck, CRV_SKIN_THETOPS, CRV_RANK_KING, 1);
        AddCards(ringo.deck, CRV_SKIN_THETOPS, CRV_RANK_ACE, 2);
        AddCards(ringo.deck, CRV_SKIN_THETOPS, CRV_RANK_JOKER, 1);
        cfg.opponents.Insert(ringo);

        // Johnson Nash - the aggressive 84 card face-card deck (4 each of A,2,3,7,8,9;
        // 8 Jacks, 8 Queens, 8 Kings, 4 Jokers) split over two sets.
        CaravanOpponentJson nash = new CaravanOpponentJson();
        nash.id = "nash";
        nash.name = "Johnson Nash";
        nash.difficulty = 3;
        nash.deckSkin = "Standard";
        nash.ante = 200;
        nash.minAnte = 100;
        nash.maxAnte = 500;
        int setSkin = CRV_SKIN_STANDARD;
        for (int half = 0; half < 2; half++)
        {
            if (half == 1)
                setSkin = CRV_SKIN_LUCKY38;
            AddCards(nash.deck, setSkin, CRV_RANK_ACE, 2);
            AddCards(nash.deck, setSkin, 1, 2);
            AddCards(nash.deck, setSkin, 2, 2);
            AddCards(nash.deck, setSkin, 6, 2);
            AddCards(nash.deck, setSkin, 7, 2);
            AddCards(nash.deck, setSkin, 8, 2);
            AddCards(nash.deck, setSkin, CRV_RANK_JACK, 4);
            AddCards(nash.deck, setSkin, CRV_RANK_QUEEN, 4);
            AddCards(nash.deck, setSkin, CRV_RANK_KING, 4);
            AddCards(nash.deck, setSkin, CRV_RANK_JOKER, 2);
        }
        cfg.opponents.Insert(nash);

        // A strong generic opponent with a full random deck.
        CaravanOpponentJson shark = new CaravanOpponentJson();
        shark.id = "shark";
        shark.name = "Card Shark";
        shark.difficulty = 3;
        shark.deckSkin = "Gomorrah";
        shark.ante = 300;
        shark.minAnte = 100;
        shark.maxAnte = 1000;
        cfg.opponents.Insert(shark);
    }

    static CaravanOpponentJson FindOpponent(string id)
    {
        EnsureInit();
        for (int i = 0; i < s_Config.opponents.Count(); i++)
        {
            CaravanOpponentJson o = s_Config.opponents.Get(i);
            if (o && o.id == id)
                return o;
        }
        return null;
    }

    // ----- stats -----------------------------------------------------------------

    private static CaravanStatsJson LoadStats(string uid)
    {
        CaravanStatsJson st = new CaravanStatsJson();
        st.uid = uid;
        string path = CARAVAN_PLAYER_FOLDER + uid + ".json";
        if (FileExist(path))
        {
            string err;
            if (!JsonFileLoader<CaravanStatsJson>.LoadFile(path, st, err))
                Print("[PNV_Caravan] stats parse error (" + uid + ") -> " + err);
        }
        return st;
    }

    private static void SaveStats(CaravanStatsJson st)
    {
        if (!st || st.uid == "")
            return;
        string err;
        if (!JsonFileLoader<CaravanStatsJson>.SaveFile(CARAVAN_PLAYER_FOLDER + st.uid + ".json", st, err))
            Print("[PNV_Caravan] Failed saving stats (" + st.uid + ") -> " + err);
    }

    // ----- decks -----------------------------------------------------------------

    // Every playing card the player carries (EnumerateInventory recurses into deck boxes).
    static void CollectPlayerCards(PlayerBase player, out array<int> cards)
    {
        array<EntityAI> items = new array<EntityAI>;
        player.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, items);
        for (int i = 0; i < items.Count(); i++)
        {
            EntityAI e = items.Get(i);
            if (!e)
                continue;
            int code = CaravanCards.FromClassName(e.GetType());
            if (code >= 0)
                cards.Insert(code);
        }
    }

    private static bool BuildPlayerDeck(PlayerBase player, out array<int> deck, out string err)
    {
        array<int> ownedCards = new array<int>;
        CollectPlayerCards(player, ownedCards);
        if (ownedCards.Count() < s_Config.minPlayerCards)
        {
            err = "You need at least " + s_Config.minPlayerCards.ToString() + " playing cards to play Caravan (you have " + ownedCards.Count() + ").";
            return false;
        }
        // Random starting set: shuffle everything the player owns and keep the first N.
        CaravanCards.Shuffle(ownedCards);
        int size = ownedCards.Count();
        if (size > s_Config.maxPlayerDeck)
            size = s_Config.maxPlayerDeck;
        for (int i = 0; i < size; i++)
            deck.Insert(ownedCards.Get(i));
        if (!CaravanGame.PrepareDeck(deck))
        {
            err = "Your cards do not include enough numeral cards to open a game.";
            return false;
        }
        err = "";
        return true;
    }

    private static bool BuildOpponentDeck(CaravanOpponentJson opp, int playerDeckSize, out array<int> deck)
    {
        if (opp.deck && opp.deck.Count() > 0)
        {
            for (int i = 0; i < opp.deck.Count(); i++)
            {
                int code = CaravanCards.FromClassName(opp.deck.Get(i));
                if (code >= 0)
                    deck.Insert(code);
                else
                    Print("[PNV_Caravan] opponent " + opp.id + ": unknown card '" + opp.deck.Get(i) + "'");
            }
        }
        else
        {
            int size = opp.deckSize;
            if (size <= 0)
                size = playerDeckSize;
            if (size < s_Config.minPlayerCards)
                size = s_Config.minPlayerCards;
            int skin = CaravanCards.SkinFromName(opp.deckSkin);
            if (skin < 0)
                skin = CRV_SKIN_THETOPS;
            // Sample from as many full sets as needed, round-robin like the reference
            // implementation so duplicates stay evenly spread.
            int sets = (size + 53) / 54;
            array<ref array<int>> pool = new array<ref array<int>>;
            for (int s = 0; s < sets; s++)
            {
                array<int> one = new array<int>;
                CaravanCards.BuildFullDeck(skin, one);
                CaravanCards.Shuffle(one);
                pool.Insert(one);
            }
            int next = 0;
            while (deck.Count() < size)
            {
                array<int> src = pool.Get(next);
                if (src.Count() > 0)
                {
                    deck.Insert(src.Get(src.Count() - 1));
                    src.RemoveOrdered(src.Count() - 1);
                }
                next = (next + 1) % sets;
            }
        }
        return CaravanGame.PrepareDeck(deck);
    }

    // ----- session lifecycle -------------------------------------------------------

    static void RequestStart(PlayerBase player, PlayerIdentity identity, string requestedOpp, int requestedAnte, Object source)
    {
        EnsureInit();
        if (!player || !identity)
            return;
        string uid = identity.GetId();

        // Leaving an unfinished game to start another forfeits it.
        if (s_Sessions.Contains(uid))
            Leave(identity);

        if (!source)
        {
            SendError(identity, "There is nobody to play with.");
            return;
        }

        string oppId = "";
        bool practice = false;
        if (source.IsKindOf("PNV_Gear_CardDeckBox_Base"))
        {
            EntityAI box = EntityAI.Cast(source);
            if (!box || box.GetHierarchyRootPlayer() != player)
            {
                SendError(identity, "You need your own deck box for that.");
                return;
            }
            oppId = CaravanSource.PRACTICE_OPPONENT;
            practice = true;
        }
        else
        {
            oppId = CaravanSource.GetOpponentId(source);
            if (oppId == "")
            {
                SendError(identity, "They do not play Caravan.");
                return;
            }
            if (vector.Distance(source.GetPosition(), player.GetPosition()) > s_Config.npcRange)
            {
                SendError(identity, "You are too far from the table.");
                return;
            }
            // A dialogue choice may name another configured opponent profile.
            if (requestedOpp != "" && requestedOpp != oppId && FindOpponent(requestedOpp))
                oppId = requestedOpp;
        }

        CaravanOpponentJson opp = FindOpponent(oppId);
        if (!opp)
        {
            SendError(identity, "Unknown Caravan opponent '" + oppId + "'. Check opponents.json.");
            return;
        }

        int ante = opp.ante;
        if (practice)
            ante = 0;
        else if (opp.maxAnte > 0 && requestedAnte > 0)
        {
            ante = requestedAnte;
            if (ante < opp.minAnte)
                ante = opp.minAnte;
            if (ante > opp.maxAnte)
                ante = opp.maxAnte;
        }

        string err;
        array<int> myDeck = new array<int>;
        if (!BuildPlayerDeck(player, myDeck, err))
        {
            SendError(identity, err);
            return;
        }
        array<int> aiDeck = new array<int>;
        if (!BuildOpponentDeck(opp, myDeck.Count(), aiDeck))
        {
            SendError(identity, opp.name + "'s deck is not playable. Check opponents.json.");
            return;
        }

        if (ante > 0)
        {
            int balance = TradeCurrencyRegistry.GetPlayerBalance(player, s_Config.currencyFamily);
            if (balance < ante)
            {
                SendError(identity, "You need " + ante.ToString() + " caps to sit at this table (you have " + balance.ToString() + ").");
                return;
            }
            TradeCurrencyRegistry.ConsumeFromPlayer(player, s_Config.currencyFamily, ante);
        }

        CaravanSession s = new CaravanSession();
        s.player = player;
        s.identity = identity;
        s.uid = uid;
        s.opp = opp;
        s.ante = ante;
        s.stats = LoadStats(uid);
        s.game = new CaravanGame();
        int first = 0;
        if (opp.opponentFirst != 0)
            first = 1;
        s.game.Start(myDeck, aiDeck, first);
        s_Sessions.Set(uid, s);

        Print("[PNV_Caravan] " + uid + " vs " + opp.id + " (ante " + ante.ToString() + ", deck " + myDeck.Count() + "/" + aiDeck.Count() + ")");
        Send(s, "");
        if (s.game.turn == 1)
            ScheduleAI(s);
    }

    static void HandleMove(PlayerIdentity identity, int option, int handIdx, int track, int pos)
    {
        EnsureInit();
        if (!identity)
            return;
        CaravanSession s;
        if (!s_Sessions.Find(identity.GetId(), s))
        {
            SendError(identity, "You are not seated at a table.");
            return;
        }
        if (s.game.IsFinished())
        {
            Send(s, "");
            return;
        }
        if (s.game.turn != 0 || s.aiPending)
        {
            Send(s, "Wait for " + s.opp.name + " to finish the move.");
            return;
        }
        string err;
        if (!s.game.Apply(0, option, handIdx, track, pos, err))
        {
            Send(s, err);
            return;
        }
        Send(s, "");
        if (s.game.IsFinished())
            Settle(s);
        else
            ScheduleAI(s);
    }

    static void Leave(PlayerIdentity identity)
    {
        EnsureInit();
        if (!identity)
            return;
        CaravanSession s;
        if (!s_Sessions.Find(identity.GetId(), s))
            return;
        if (!s.game.IsFinished())
        {
            s.game.Forfeit(0);
            Settle(s);
            Print("[PNV_Caravan] " + s.uid + " forfeited against " + s.opp.id);
        }
        s_Sessions.Remove(identity.GetId());
    }

    static void OnDisconnect(PlayerBase player)
    {
        if (player && player.GetIdentity())
            Leave(player.GetIdentity());
    }

    // ----- computer opponent -------------------------------------------------------

    private static void ScheduleAI(CaravanSession s)
    {
        if (s.aiPending)
            return;
        s.aiPending = true;
        int delay = s_Config.aiDelayMs;
        if (delay < 200)
            delay = 200;
        // Scheduled through the mission instance (CallLater wants an object method).
        MissionServer ms = MissionServer.Cast(GetGame().GetMission());
        if (ms)
            ms.CaravanScheduleAI(s.uid, delay);
        else
            s.aiPending = false;
    }

    static void AITick(string uid)
    {
        CaravanSession s;
        if (!s_Sessions || !s_Sessions.Find(uid, s))
            return;
        s.aiPending = false;
        if (s.game.IsFinished() || s.game.turn != 1)
            return;

        int option, handIdx, track, pos;
        string err;
        bool moved = false;
        if (CaravanAI.ChooseMove(s.game, 1, s.opp.difficulty, option, handIdx, track, pos))
            moved = s.game.Apply(1, option, handIdx, track, pos, err);
        if (!moved)
        {
            // Should not happen; discard the first card, else concede.
            if (!s.game.Apply(1, CRV_OPT_DISCARD, 0, -1, -1, err))
            {
                Print("[PNV_Caravan] AI had no legal move (" + err + "), conceding.");
                s.game.Forfeit(1);
            }
        }
        Send(s, "");
        if (s.game.IsFinished())
            Settle(s);
    }

    // ----- settlement ---------------------------------------------------------------

    private static void Settle(CaravanSession s)
    {
        if (s.settled || !s.game.IsFinished())
            return;
        s.settled = true;
        if (s.game.winner == 0)
        {
            s.stats.wins = s.stats.wins + 1;
            s.stats.netTotal = s.stats.netTotal + s.ante;
            if (s.ante > 0 && s.player)
                TradeCurrencyRegistry.PayPlayer(s.player, s_Config.currencyFamily, s.ante * 2);
        }
        else
        {
            s.stats.losses = s.stats.losses + 1;
            s.stats.netTotal = s.stats.netTotal - s.ante;
        }
        SaveStats(s.stats);
        Send(s, "");
    }

    // ----- transport ------------------------------------------------------------------

    private static void Send(CaravanSession s, string message)
    {
        if (!s || !s.identity)
            return;
        CaravanSnapshotJson snap = CaravanNet.FromGame(s.game, 0);
        s.seq = s.seq + 1;
        snap.seq = s.seq;
        snap.ante = s.ante;
        snap.netTotal = s.stats.netTotal;
        snap.wins = s.stats.wins;
        snap.losses = s.stats.losses;
        snap.oppName = s.opp.name;
        snap.message = message;
        SendJson(s.identity, CaravanNet.Serialize(snap));
    }

    static void SendError(PlayerIdentity identity, string message)
    {
        CaravanSnapshotJson snap = new CaravanSnapshotJson();
        snap.phase = CRV_PHASE_ERROR;
        snap.message = message;
        SendJson(identity, CaravanNet.Serialize(snap));
    }

    // 500-char chunks, like every other PNV JSON payload.
    private static void SendJson(PlayerIdentity identity, string json)
    {
        if (!identity || json == "")
            return;
        int len = json.Length();
        const int CHUNK = 500;
        int total = len / CHUNK;
        if (len % CHUNK != 0)
            total = total + 1;
        if (total == 0)
            total = 1;
        int pos = 0;
        for (int i = 0; i < total; i++)
        {
            int take = CHUNK;
            if (len - pos < take)
                take = len - pos;
            string chunk = "";
            if (take > 0)
                chunk = json.Substring(pos, take);
            GetRPCManager().SendRPC("PNV_Caravan", "RPCCaravanSnapshotChunk", new Param3<int, int, string>(i, total, chunk), true, identity);
            pos = pos + take;
        }
    }
}
