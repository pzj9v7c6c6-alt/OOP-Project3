using System.Text.Json;
using Microsoft.AspNetCore.SignalR;

namespace XoWeb;

/// <summary>What the browser receives after every change.</summary>
public sealed record PlayerView(string Name, char Symbol, bool Connected);

public sealed record RoomView(
    string Code, int GameId, string GameName, string Tagline,
    string Input, string Symbols, bool TokenMove, bool VsComputer,
    PlayerView? X, PlayerView? O, JsonElement State);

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

        var me = room.PlayerFor(Context.ConnectionId);
        if (me is null) return;

        var other = me.Symbol == 'X' ? room.O : room.X;
        if (other.ConnectionId is null) return;

        await Clients.Client(other.ConnectionId).SendAsync("voice-signal", payload);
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
            await Clients.Caller.SendAsync("error", "That room is full.");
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
            JsonDocument.Parse(Engine.State(room.Handle)).RootElement.Clone());

        return Clients.Group(room.Code).SendAsync("room", view);
    }
}
