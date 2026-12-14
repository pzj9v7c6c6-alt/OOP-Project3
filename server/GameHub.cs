using System.Text.Json;
using Microsoft.AspNetCore.SignalR;

namespace XoWeb;

/// <summary>What the browser receives after every change.</summary>
public sealed record PlayerView(string Name, char Symbol, bool Connected);

public sealed record RoomView(
    string Code, int GameId, string GameName, string Tagline,
    string Input, string Symbols, bool TokenMove, bool VsComputer,
    PlayerView? X, PlayerView? O, int Watchers, JsonElement State);

public sealed class GameHub : Hub
{
    private readonly RoomManager _rooms;

    public GameHub(RoomManager rooms) => _rooms = rooms;

    public override async Task OnConnectedAsync()
    {
        await Clients.Caller.SendAsync("voice-id", Context.ConnectionId);
        await base.OnConnectedAsync();
    }

    public Task<string[]> GetGames() => Task.FromResult(Engine.GameCatalog().ToArray());

    /// <summary>Voice chat: hand a WebRTC signal to the other player in the room.</summary>
    public async Task VoiceSignal(string payload)
    {
        var room = _rooms.ForConnection(Context.ConnectionId);
        if (room is null) return;

        if (room.PlayerFor(Context.ConnectionId) is null && !room.IsWatcher(Context.ConnectionId)) return;

        // the payload names its target, so a small voice mesh needs no routing table
        await Clients.OthersInGroup(room.Code).SendAsync("voice-signal", payload);
    }

    /// <summary>A person on the bench asks a player for their seat.</summary>
    public async Task AskSeat()
    {
        var room = _rooms.ForConnection(Context.ConnectionId);
        if (room is null || !room.IsWatcher(Context.ConnectionId)) return;

        var name = room.Watchers.TryGetValue(Context.ConnectionId, out var n) ? n : "A watcher";
        // both players hear it; whoever accepts first takes the swap
        foreach (var seat in new[] { room.X, room.O })
        {
            if (seat.ConnectionId is null) continue;
            await Clients.Client(seat.ConnectionId).SendAsync("seat-request", Context.ConnectionId, name);
        }
    }

    /// <summary>The player hands the seat over. The two people trade places.</summary>
    public async Task AnswerSeat(string watcherId, bool accept)
    {
        var room = _rooms.ForConnection(Context.ConnectionId);
        if (room is null) return;

        var me = room.PlayerFor(Context.ConnectionId);
        if (me is null) return;
        if (!room.Watchers.TryRemove(watcherId, out var watcherName)) return;

        if (!accept)
        {
            await Clients.Client(watcherId).SendAsync("seat-answer", false, "");
            return;
        }

        var symbol = me.Symbol;
        var myName = me.Name;
        room.Watchers[Context.ConnectionId] = myName;   // the player takes the bench
        me.ConnectionId = watcherId;
        me.Name = watcherName;

        await Clients.Client(watcherId).SendAsync("role", symbol.ToString(), myName);
        await Clients.Client(Context.ConnectionId).SendAsync("role", "S", watcherName);

        // the other player's prompt is moot now
        var other = room.PlayerAt(symbol == 'X' ? 'O' : 'X');
        if (other?.ConnectionId is not null)
            await Clients.Client(other.ConnectionId).SendAsync("seat-cancel");

        await Broadcast(room);
    }

    /// <summary>One slice of someone's microphone, relayed to everyone else in the room.
    /// Audio goes through the server so no router or NAT can block it.</summary>
    public async Task AudioChunk(string data)
    {
        var room = _rooms.ForConnection(Context.ConnectionId);
        if (room is null) return;
        if (room.PlayerFor(Context.ConnectionId) is null && !room.IsWatcher(Context.ConnectionId)) return;
        if (string.IsNullOrEmpty(data) || data.Length > 120000) return;

        await Clients.OthersInGroup(room.Code).SendAsync("audio-chunk", Context.ConnectionId, data);
    }

    /// <summary>An emoji that floats up the screen for everyone in the room.</summary>
    public async Task React(string emoji)
    {
        var room = _rooms.ForConnection(Context.ConnectionId);
        if (room is null) return;

        var name = room.PlayerFor(Context.ConnectionId)?.Name;
        if (string.IsNullOrEmpty(name) && room.Watchers.TryGetValue(Context.ConnectionId, out var watcher)) name = watcher;
        if (string.IsNullOrEmpty(name)) return;

        var clean = (emoji ?? "").Trim();
        if (clean.Length == 0 || clean.Length > 8) return;

        await Clients.Group(room.Code).SendAsync("reaction", name, clean);
    }

    public async Task CreateRoom(int gameId, string playerName, int opponent)
    {
        var games = Engine.GameCatalog();
        if (gameId < 0 || gameId >= games.Count)
        {
            await Clients.Caller.SendAsync("error", "That game does not exist.");
            return;
        }

        var info = JsonDocument.Parse(games[gameId]).RootElement;
        var room = _rooms.Create(
            gameId,
            info.GetProperty("name").GetString() ?? "",
            info.GetProperty("tagline").GetString() ?? "",
            info.GetProperty("input").GetString() ?? "cell",
            info.GetProperty("symbols").GetString() ?? "",
            info.GetProperty("tokenMove").GetBoolean(),
            opponent);

        room.Handle = Engine.Create(gameId, opponent);
        room.X.ConnectionId = Context.ConnectionId;
        room.X.Name = Clean(playerName, "Player 1");
        _rooms.Remember(Context.ConnectionId, room.Code);

        await Groups.AddToGroupAsync(Context.ConnectionId, room.Code);
        await Clients.Caller.SendAsync("welcome", room.Code, "X");
        await Broadcast(room);
    }

    public async Task JoinRoom(string code, string playerName)
    {
        var room = _rooms.Find(code ?? "");
        if (room is null)
        {
            await Clients.Caller.SendAsync("error", "No room with that code.");
            return;
        }

        var seat = room.FreeSeat();
        if (seat is null)
        {
            if (!room.AddWatcher(Context.ConnectionId, Clean(playerName, "Watcher")))
            {
                await Clients.Caller.SendAsync("error", "This room is full, even the seats on the bench.");
                return;
            }

            _rooms.Remember(Context.ConnectionId, room.Code);
            await Groups.AddToGroupAsync(Context.ConnectionId, room.Code);
            await Clients.Caller.SendAsync("welcome", room.Code, "S");
            await Broadcast(room);
            return;
        }

        seat.ConnectionId = Context.ConnectionId;
        seat.Name = Clean(playerName, seat.Symbol == 'X' ? "Player 1" : "Player 2");
        _rooms.Remember(Context.ConnectionId, room.Code);

        await Groups.AddToGroupAsync(Context.ConnectionId, room.Code);
        await Clients.Caller.SendAsync("welcome", room.Code, seat.Symbol.ToString());
        await Broadcast(room);
    }

    public async Task Move(int row, int col, string? symbol, int selRow = -1, int selCol = -1)
    {
        var room = _rooms.ForConnection(Context.ConnectionId);
        if (room is null) return;

        var me = room.PlayerFor(Context.ConnectionId);
        if (me is null) return;

        lock (room.Sync)
        {
            if (Engine.IsOver(room.Handle)) return;

            // The server decides whether this move is allowed; the browser never does.
            if (Engine.Turn(room.Handle) != me.Symbol) return;

            char placed = me.Symbol;
            if (room.Input == "letter")
            {
                char chosen = string.IsNullOrEmpty(symbol) ? '\0' : char.ToUpperInvariant(symbol[0]);
                if (!IsAllowedSymbol(room, chosen)) return;
                placed = chosen;
            }

            if (!Engine.Move(room.Handle, row, col, placed, selRow, selCol)) return;

            if (room.VsComputer)
            {
                for (int i = 0; i < 4 && !Engine.IsOver(room.Handle) && Engine.IsAiTurn(room.Handle); i++)
                    Engine.AiMove(room.Handle);
            }
        }

        await Broadcast(room);
    }

    public async Task Restart()
    {
        var room = _rooms.ForConnection(Context.ConnectionId);
        if (room is null) return;
        if (room.PlayerFor(Context.ConnectionId) is null) return;

        lock (room.Sync)
        {
            Engine.Destroy(room.Handle);
            room.Handle = Engine.Create(room.GameId, room.Opponent);
        }

        await Broadcast(room);
    }

    public async Task LeaveRoom()
    {
        var room = _rooms.ForConnection(Context.ConnectionId);
        if (room is null) return;

        await Groups.RemoveFromGroupAsync(Context.ConnectionId, room.Code);
        _rooms.Forget(Context.ConnectionId);

        var me = room.PlayerFor(Context.ConnectionId);
        if (me is not null) me.ConnectionId = null;
        room.RemoveWatcher(Context.ConnectionId);

        if (room.IsEmpty) _rooms.Drop(room);
        else await Broadcast(room);
    }

    public override async Task OnDisconnectedAsync(Exception? exception)
    {
        var room = _rooms.ForConnection(Context.ConnectionId);
        if (room is not null)
        {
            var me = room.PlayerFor(Context.ConnectionId);
            if (me is not null) me.ConnectionId = null;
            room.RemoveWatcher(Context.ConnectionId);
            _rooms.Forget(Context.ConnectionId);

            if (room.IsEmpty) _rooms.Drop(room);
            else await Broadcast(room);
        }

        await base.OnDisconnectedAsync(exception);
    }

    private static bool IsAllowedSymbol(Room room, char symbol)
    {
        if (symbol == '\0') return false;
        if (room.Symbols.Length > 0) return room.Symbols.Contains(symbol, StringComparison.OrdinalIgnoreCase);
        return symbol >= 'A' && symbol <= 'Z';   // Word Tic-Tac-Toe takes any letter
    }

    private static string Clean(string? name, string fallback)
    {
        var trimmed = (name ?? "").Trim();
        if (trimmed.Length == 0) return fallback;
        return trimmed.Length > 18 ? trimmed[..18] : trimmed;
    }

    private Task Broadcast(Room room)
    {
        var view = new RoomView(
            room.Code, room.GameId, room.GameName, room.Tagline,
            room.Input, room.Symbols, room.TokenMove, room.VsComputer,
            room.X.Connected ? new PlayerView(room.X.Name, 'X', true) : null,
            room.O.Connected ? new PlayerView(room.O.Name, 'O', true)
                : room.VsComputer ? new PlayerView(room.Opponent == 2 ? "Smart AI" : "Computer", 'O', true)
                : null,
            room.Watchers.Count,
            JsonDocument.Parse(Engine.State(room.Handle)).RootElement.Clone());

        return Clients.Group(room.Code).SendAsync("room", view);
    }
}
