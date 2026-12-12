using System.Runtime.InteropServices;
using System.Text;

namespace XoWeb;

/// <summary>
/// The only place that talks to the C++ engine. Everything here is a plain C
/// function exported by GameEngine.dll; the C# side never sees a C++ object.
/// </summary>
internal static class Engine
{
    private const string Lib = "GameEngine";
    private const int BufferSize = 32 * 1024;

    [DllImport(Lib)] private static extern int xo_game_count();
    [DllImport(Lib)] private static extern int xo_game_info(int index, StringBuilder buffer, int length);
    [DllImport(Lib)] private static extern int xo_create(int gameIndex, int opponent);
    [DllImport(Lib)] private static extern void xo_destroy(int handle);
    [DllImport(Lib)] private static extern int xo_state(int handle, StringBuilder buffer, int length);
    [DllImport(Lib)] private static extern int xo_move(int handle, int row, int col, byte symbol, int selRow, int selCol);
    [DllImport(Lib)] private static extern int xo_ai_move(int handle);
    [DllImport(Lib)] private static extern int xo_ai_turn(int handle);
    [DllImport(Lib)] private static extern byte xo_turn(int handle);
    [DllImport(Lib)] private static extern int xo_over(int handle);

    private static readonly StringBuilder SharedBuffer = new(BufferSize);

    public static IReadOnlyList<string> GameCatalog()
    {
        var games = new List<string>();
        int count = xo_game_count();
        for (int i = 0; i < count; i++)
        {
            xo_game_info(i, SharedBuffer, BufferSize);
            games.Add(SharedBuffer.ToString());
        }
        return games;
    }

    public static int Create(int gameIndex, int opponent) => xo_create(gameIndex, opponent);

    public static void Destroy(int handle) => xo_destroy(handle);

    public static string State(int handle)
    {
        xo_state(handle, SharedBuffer, BufferSize);
        return SharedBuffer.ToString();
    }

    public static bool Move(int handle, int row, int col, char symbol, int selRow = -1, int selCol = -1)
        => xo_move(handle, row, col, (byte)symbol, selRow, selCol) == 1;

    public static bool AiMove(int handle) => xo_ai_move(handle) == 1;

    public static bool IsAiTurn(int handle) => xo_ai_turn(handle) == 1;

    public static char Turn(int handle) => (char)xo_turn(handle);

    public static bool IsOver(int handle) => xo_over(handle) == 1;
}
