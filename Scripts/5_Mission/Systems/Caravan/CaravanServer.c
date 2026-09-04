// Server-authoritative Caravan minigame (player vs computer, and player vs player).
//
// One CaravanSession per table. A session has one seat (vs the computer) or two
// (vs another player at a PNVCaravan { pvp = 1 } table). Each seated player's deck is
// built from every playing card in their inventory (loose cards and cards inside deck
// boxes): a random subset of min 30 / max maxPlayerDeck cards. Antes are taken in
// caps via the trade currency registry when sitting down and paid back double to the
// winner; a PvP host who leaves before an opponent arrives is refunded. Win / loss /
// net totals persist per player.
//
// Computer opponents are described in $profile:ProjectNewVegas/Caravan/opponents.json.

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
    int npcRange = 6;            // max distance (m) to the NPC / table you are playing at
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

// One human at the table. index = their player index in the CaravanGame (0 or 1).
class CaravanSeat
{
    PlayerBase player;
    PlayerIdentity identity;
    string uid;
    string name;
    int index;
    ref CaravanStatsJson stats;
}

class CaravanSession
{
    ref array<ref CaravanSeat> seats;
    bool pvp;
    Object table;                 // PvP table object (null vs the computer)
    ref CaravanGame game;         // null while a PvP host is waiting for an opponent
    ref CaravanOpponentJson opp;  // computer opponent (null in PvP)
    int ante;
    int seq;
    bool settled;
    bool aiPending;

    void CaravanSession()
    {
        seats = new array<ref CaravanSeat>;
    }

    CaravanSeat SeatOf(string uid)
    {
        for (int i = 0; i < seats.Count(); i++)
        {
            if (seats.Get(i).uid == uid)
                return seats.Get(i);
        }
        return null;
    }

    CaravanSeat SeatAt(int index)
    {
        for (int i = 0; i < seats.Count(); i++)
        {
            if (seats.Get(i).index == index)
                return seats.Get(i);
        }
        return null;
    }

    // Display name of whoever sits opposite "seat".
    string OpponentName(CaravanSeat seat)
    {
        if (!pvp)
        {
            if (opp)
                return opp.name;
            return "";
        }
        CaravanSeat other = SeatAt(1 - seat.index);
        if (other)
            return other.name;
        return "";
    }
}

class CaravanServer
{
    private static ref CaravanConfigJson s_Config;
    private static ref map<string, ref CaravanSession> s_Sessions;   // player uid -> session (both uids in PvP)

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

    // ----- helpers ---------------------------------------------------------------

    private static CaravanSeat MakeSeat(PlayerBase player, PlayerIdentity identity, int index)
    {
        CaravanSeat seat = new CaravanSeat();
        seat.player = player;
        seat.identity = identity;
        seat.uid = identity.GetId();
        seat.name = identity.GetName();
        seat.index = index;
        seat.stats = LoadStats(seat.uid);
        return seat;
    }

    // Takes the ante from the player; false (with a message) when they cannot afford it.
    private static bool TakeAnte(PlayerBase player, PlayerIdentity identity, int ante)
    {
        if (ante <= 0)
            return true;
        int balance = TradeCurrencyRegistry.GetPlayerBalance(player, s_Config.currencyFamily);
        if (balance < ante)
        {
            SendError(identity, "You need " + ante.ToString() + " caps to sit at this table (you have " + balance.ToString() + ").");
            return false;
        }
        TradeCurrencyRegistry.ConsumeFromPlayer(player, s_Config.currencyFamily, ante);
        return true;
    }

    private static void Refund(CaravanSeat seat, int amount)
    {
        if (amount > 0 && seat && seat.player)
            TradeCurrencyRegistry.PayPlayer(seat.player, s_Config.currencyFamily, amount);
    }

    // The PvP session at "table" that still has an empty second seat, if any.
    private static CaravanSession FindWaitingSession(Object table)
    {
        array<string> keys = s_Sessions.GetKeyArray();
        for (int i = 0; i < keys.Count(); i++)
        {
            CaravanSession s = s_Sessions.Get(keys.Get(i));
            if (s && s.pvp && !s.game && s.table == table && s.seats.Count() == 1)
                return s;
        }
        return null;
    }

    // ----- session lifecycle -------------------------------------------------------

    static void RequestStart(PlayerBase player, PlayerIdentity identity, string requestedOpp, int requestedAnte, Object source)
    {
        EnsureInit();
        if (!player || !identity)
            return;
        string uid = identity.GetId();

        // Leaving an unfinished game to start another forfeits it (a waiting host is refunded).
        if (s_Sessions.Contains(uid))
            Leave(identity);

        if (!source)
        {
            SendError(identity, "There is nobody to play with.");
            return;
        }

        if (CaravanSource.IsPvpTable(source))
        {
            JoinTable(player, identity, source, requestedAnte);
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
        if (!TakeAnte(player, identity, ante))
            return;

        CaravanSession s = new CaravanSession();
        s.pvp = false;
        s.opp = opp;
        s.ante = ante;
        s.seats.Insert(MakeSeat(player, identity, 0));
        s.game = new CaravanGame();
        int first = 0;
        if (opp.opponentFirst != 0)
            first = 1;
        s.game.Start(myDeck, aiDeck, first);
        s_Sessions.Set(uid, s);

        Print("[PNV_Caravan] " + uid + " vs " + opp.id + " (ante " + ante.ToString() + ", deck " + myDeck.Count() + "/" + aiDeck.Count() + ")");
        SendAll(s, "");
        if (s.game.turn == 1)
            ScheduleAI(s);
    }

    // Player-vs-player. requestedAnte < 0 is a query: the server answers with an ante
    // prompt (SET_ANTE when the table is free, ACCEPT_ANTE when a host is waiting). A
    // second call with the chosen / accepted ante seats the player. The host's ante lives
    // in the session, so it disappears with the host if they leave before a game starts.
    private static void JoinTable(PlayerBase player, PlayerIdentity identity, Object table, int requestedAnte)
    {
        string uid = identity.GetId();
        if (vector.Distance(table.GetPosition(), player.GetPosition()) > s_Config.npcRange)
        {
            SendError(identity, "You are too far from the table.");
            return;
        }
        string err;
        array<int> myDeck = new array<int>;
        if (!BuildPlayerDeck(player, myDeck, err))
        {
            SendError(identity, err);
            return;
        }
        int defAnte, minAnte, maxAnte, step;
        CaravanSource.GetTableAnteRange(table, defAnte, minAnte, maxAnte, step);
        int balance = TradeCurrencyRegistry.GetPlayerBalance(player, s_Config.currencyFamily);

        CaravanSession s = FindWaitingSession(table);
        if (!s)
        {
            // Table is free: this player hosts and sets the ante.
            if (requestedAnte < 0)
            {
                SendAntePrompt(identity, CRV_PHASE_SET_ANTE, defAnte, minAnte, maxAnte, step, balance, "");
                return;
            }
            int ante = requestedAnte;
            if (ante < minAnte)
                ante = minAnte;
            if (ante > maxAnte)
                ante = maxAnte;
            if (ante > balance)
            {
                // The chooser caps at the balance client-side; never trust it.
                SendAntePrompt(identity, CRV_PHASE_SET_ANTE, defAnte, minAnte, maxAnte, step, balance, "You do not carry that many caps.");
                return;
            }
            if (!TakeAnte(player, identity, ante))
                return;
            s = new CaravanSession();
            s.pvp = true;
            s.table = table;
            s.ante = ante;
            s.seats.Insert(MakeSeat(player, identity, 0));
            s_Sessions.Set(uid, s);
            Print("[PNV_Caravan] " + uid + " is hosting a PvP table (ante " + ante.ToString() + ")");
            SendWaiting(s.seats.Get(0), s);
            return;
        }

        // Someone is waiting: the newcomer must accept the host's ante.
        CaravanSeat host = s.seats.Get(0);
        if (!host.player || !host.identity)
        {
            CloseWaitingSession(s, "");
            JoinTable(player, identity, table, requestedAnte);
            return;
        }
        if (requestedAnte != s.ante)
        {
            SendAntePrompt(identity, CRV_PHASE_ACCEPT_ANTE, s.ante, minAnte, maxAnte, step, balance, host.name);
            return;
        }
        array<int> hostDeck = new array<int>;
        string hostErr;
        if (!BuildPlayerDeck(host.player, hostDeck, hostErr))
        {
            CloseWaitingSession(s, "You no longer have a playable deck; the table was closed and your ante refunded.");
            SendError(identity, "The player waiting here no longer has a playable deck. Try again.");
            return;
        }
        if (!TakeAnte(player, identity, s.ante))
            return;

        CaravanSeat guest = MakeSeat(player, identity, 1);
        s.seats.Insert(guest);
        s.game = new CaravanGame();
        s.game.Start(hostDeck, myDeck, 0);   // the host, who waited, opens
        s_Sessions.Set(uid, s);
        Print("[PNV_Caravan] PvP game: " + host.uid + " vs " + uid + " (ante " + s.ante.ToString() + ")");
        SendAll(s, "");
    }

    // Tears down a PvP table that never got its second player; the host is refunded.
    private static void CloseWaitingSession(CaravanSession s, string message)
    {
        for (int i = 0; i < s.seats.Count(); i++)
        {
            CaravanSeat seat = s.seats.Get(i);
            Refund(seat, s.ante);
            if (message != "" && seat.identity)
                SendError(seat.identity, message);
            s_Sessions.Remove(seat.uid);
        }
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
        CaravanSeat seat = s.SeatOf(identity.GetId());
        if (!seat)
            return;
        if (!s.game)
        {
            SendWaiting(seat, s);
            return;
        }
        if (s.game.IsFinished())
        {
            Send(seat, s, "");
            return;
        }
        if (s.game.turn != seat.index || s.aiPending)
        {
            Send(seat, s, "Wait for " + s.OpponentName(seat) + " to finish the move.");
            return;
        }
        string err;
        if (!s.game.Apply(seat.index, option, handIdx, track, pos, err))
        {
            Send(seat, s, err);
            return;
        }
        SendAll(s, "");
        if (s.game.IsFinished())
            Settle(s);
        else if (!s.pvp)
            ScheduleAI(s);
    }

    static void Leave(PlayerIdentity identity)
    {
        EnsureInit();
        if (!identity)
            return;
        string uid = identity.GetId();
        CaravanSession s;
        if (!s_Sessions.Find(uid, s))
            return;
        CaravanSeat seat = s.SeatOf(uid);
        if (!s.game)
        {
            // Waiting host left before an opponent arrived: refund, nothing to forfeit.
            Refund(seat, s.ante);
            s_Sessions.Remove(uid);
            Print("[PNV_Caravan] " + uid + " left the waiting table");
            return;
        }
        if (!s.game.IsFinished() && seat)
        {
            s.game.Forfeit(seat.index);
            Settle(s);
            Print("[PNV_Caravan] " + uid + " forfeited");
        }
        s_Sessions.Remove(uid);
    }

    static void OnDisconnect(PlayerBase player)
    {
        if (player && player.GetIdentity())
            Leave(player.GetIdentity());
    }

    // ----- computer opponent -------------------------------------------------------

    private static void ScheduleAI(CaravanSession s)
    {
        if (s.pvp || s.aiPending || s.seats.Count() == 0)
            return;
        s.aiPending = true;
        int delay = s_Config.aiDelayMs;
        if (delay < 200)
            delay = 200;
        // Scheduled through the mission instance (CallLater wants an object method).
        MissionServer ms = MissionServer.Cast(GetGame().GetMission());
        if (ms)
            ms.CaravanScheduleAI(s.seats.Get(0).uid, delay);
        else
            s.aiPending = false;
    }

    static void AITick(string uid)
    {
        CaravanSession s;
        if (!s_Sessions || !s_Sessions.Find(uid, s))
            return;
        s.aiPending = false;
        if (s.pvp || !s.game || s.game.IsFinished() || s.game.turn != 1)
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
        SendAll(s, "");
        if (s.game.IsFinished())
            Settle(s);
    }

    // ----- settlement ---------------------------------------------------------------

    private static void Settle(CaravanSession s)
    {
        if (s.settled || !s.game || !s.game.IsFinished())
            return;
        s.settled = true;
        for (int i = 0; i < s.seats.Count(); i++)
        {
            CaravanSeat seat = s.seats.Get(i);
            if (s.game.winner == seat.index)
            {
                seat.stats.wins = seat.stats.wins + 1;
                seat.stats.netTotal = seat.stats.netTotal + s.ante;
                Refund(seat, s.ante * 2);   // stake back plus the opponent's stake
            }
            else
            {
                seat.stats.losses = seat.stats.losses + 1;
                seat.stats.netTotal = seat.stats.netTotal - s.ante;
            }
            SaveStats(seat.stats);
        }
        SendAll(s, "");
    }

    // ----- transport ------------------------------------------------------------------

    private static void SendAll(CaravanSession s, string message)
    {
        for (int i = 0; i < s.seats.Count(); i++)
            Send(s.seats.Get(i), s, message);
    }

    private static void Send(CaravanSeat seat, CaravanSession s, string message)
    {
        if (!seat || !seat.identity || !s || !s.game)
            return;
        CaravanSnapshotJson snap = CaravanNet.FromGame(s.game, seat.index);
        s.seq = s.seq + 1;
        snap.seq = s.seq;
        snap.ante = s.ante;
        snap.netTotal = seat.stats.netTotal;
        snap.wins = seat.stats.wins;
        snap.losses = seat.stats.losses;
        snap.oppName = s.OpponentName(seat);
        snap.message = message;
        if (s.pvp)
            snap.pvp = 1;
        SendJson(seat.identity, CaravanNet.Serialize(snap));
    }

    private static void SendWaiting(CaravanSeat seat, CaravanSession s)
    {
        if (!seat || !seat.identity)
            return;
        CaravanSnapshotJson snap = new CaravanSnapshotJson();
        snap.phase = CRV_PHASE_WAITING;
        snap.pvp = 1;
        snap.ante = s.ante;
        snap.netTotal = seat.stats.netTotal;
        snap.wins = seat.stats.wins;
        snap.losses = seat.stats.losses;
        snap.message = "The game starts when a second player sits at this table.";
        SendJson(seat.identity, CaravanNet.Serialize(snap));
    }

    // Ante prompt for a PvP table (choose as host, or accept the host's ante as guest).
    private static void SendAntePrompt(PlayerIdentity identity, int phase, int ante, int minAnte, int maxAnte, int step, int balance, string hostName)
    {
        CaravanSnapshotJson snap = new CaravanSnapshotJson();
        snap.phase = phase;
        snap.pvp = 1;
        snap.ante = ante;
        snap.minAnte = minAnte;
        snap.maxAnte = maxAnte;
        snap.anteStep = step;
        snap.balance = balance;
        snap.oppName = hostName;
        SendJson(identity, CaravanNet.Serialize(snap));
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
