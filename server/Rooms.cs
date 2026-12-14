using System.Collections.Concurrent;

namespace XoWeb;

public sealed class Player
{
    public string? ConnectionId { get; set; }
    public string Name { get; set; } = "";
    public char Symbol { get; set; }
    public bool Connected => ConnectionId is not null;
}

/// <summary>One game in progress, plus the two seats around it.</summary>
public sealed class Room
{
    public string Code { get; init; } = "";
    public int GameId { get; init; }
    public string GameName { get; init; } = "";
    public string Tagline { get; init; } = "";
    public string Input { get; init; } = "cell";
    public string Symbols { get; init; } = "";
    public bool TokenMove { get; init; }
    public bool VsComputer { get; init; }
    public int Opponent { get; init; }

    public int Handle { get; set; }
    public Player X { get; } = new() { Symbol = 'X' };
    public Player O { get; } = new() { Symbol = 'O' };

    /// <summary>People watching this game. They can talk, but they cannot move.</summary>
    public ConcurrentDictionary<string, string> Watchers { get; } = new(StringComparer.Ordinal);
    public const int MaxWatchers = 4;

    /// <summary>The engine is single threaded per game, so every call takes this.</summary>
    public readonly object Sync = new();

    public Player? PlayerAt(char symbol) => symbol == 'X' ? X : O;

    public Player? PlayerFor(string connectionId)
    {
        if (X.ConnectionId == connectionId) return X;
        if (O.ConnectionId == connectionId) return O;
        return null;
    }

    public Player? FreeSeat()
    {
        if (!X.Connected) return X;
        if (!O.Connected) return O;
        return null;
    }

    public bool IsWatcher(string connectionId) => Watchers.ContainsKey(connectionId);

    public bool AddWatcher(string connectionId, string name)
    {
        if (Watchers.Count >= MaxWatchers) return false;
        Watchers[connectionId] = name;
        return true;
    }

    public bool RemoveWatcher(string connectionId) => Watchers.TryRemove(connectionId, out _);

    public bool IsEmpty => !X.Connected && !O.Connected && Watchers.IsEmpty;
}

public sealed class RoomManager
{
    private readonly ConcurrentDictionary<string, Room> _rooms = new(StringComparer.OrdinalIgnoreCase);
    private readonly ConcurrentDictionary<string, string> _byConnection = new();

    private const string Alphabet = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";

    public Room Create(int gameId, string gameName, string tagline, string input,
                       string symbols, bool tokenMove, int opponent)
    {
        string code;
        do
        {
            code = string.Create(5, 0, (span, _) =>
            {
                for (int i = 0; i < span.Length; i++)
                    span[i] = Alphabet[Random.Shared.Next(Alphabet.Length)];
            });
        }
        while (!_rooms.TryAdd(code, new Room
        {
            Code = code,
            GameId = gameId,
            GameName = gameName,
            Tagline = tagline,
            Input = input,
            Symbols = symbols,
            TokenMove = tokenMove,
            VsComputer = opponent != 0,
            Opponent = opponent,
        }));

        return _rooms[code];
    }

    public Room? Find(string code) =>
        _rooms.TryGetValue(code.Trim().ToUpperInvariant(), out var room) ? room : null;

    public Room? ForConnection(string connectionId) =>
        _byConnection.TryGetValue(connectionId, out var code) ? Find(code) : null;

    public void Remember(string connectionId, string code) => _byConnection[connectionId] = code;

    public void Forget(string connectionId) => _byConnection.TryRemove(connectionId, out _);

    public void Drop(Room room)
    {
        if (room.X.ConnectionId is not null) _byConnection.TryRemove(room.X.ConnectionId, out _);
        if (room.O.ConnectionId is not null) _byConnection.TryRemove(room.O.ConnectionId, out _);
        lock (room.Sync) Engine.Destroy(room.Handle);
        _rooms.TryRemove(room.Code, out _);
    }
}
