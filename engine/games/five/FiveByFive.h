#pragma once
#include "../../BoardGame_Framework.h"
#include <cctype>


class FivebyFiveBoard :public bgf::Board<char>
{

private:

	static char to_upper_sym(char c)
	{
		return static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
	}

public:

	FivebyFiveBoard() :Board(5, 5, '0') {}


	bool update_board(const bgf::Move<char>& move) override
	{
		int x = move.get_x();
		int y = move.get_y();
		char sym = to_upper_sym(move.get_symbol());
		if (in_bounds(x, y))
		{
			if (board[x][y] == '0' && n_moves != 24)
			{
				board[x][y] = sym;

				n_moves++;

				return true;

			}
			return false;
		}
		return false;

	}

	int count_three_in_a_row(char sym) const
	{
		int count = 0;
		sym = to_upper_sym(sym);
		if (n_moves == 24)
		{
			for (int i = 0; i < 5; i++)
			{

				for (int j = 0; j < 3; j++)
				{
					if (to_upper_sym(board[i][j]) == sym &&
						to_upper_sym(board[i][j + 1]) == sym &&
						to_upper_sym(board[i][j + 2]) == sym) count++;

				}

			}
			for (int i = 0; i < 5; i++)
			{

				for (int j = 0; j < 3; j++)
				{
					if (to_upper_sym(board[j][i]) == sym &&
						to_upper_sym(board[j + 1][i]) == sym &&
						to_upper_sym(board[j + 2][i]) == sym) count++;

				}

			}

			// ( / )
			for (int i = 0; i < 3; i++)
			{
				for (int j = 2; j < 5; j++)
				{
					if (to_upper_sym(board[i][j]) == sym &&
						to_upper_sym(board[i + 1][j - 1]) == sym &&
						to_upper_sym(board[i + 2][j - 2]) == sym)
					{
						count++;
					}
				}
			}

			// ( \ )
			for (int i = 0; i < 3; i++)
			{
				for (int j = 0; j < 3; j++)
				{
					if (to_upper_sym(board[i][j]) == sym &&
						to_upper_sym(board[i + 1][j + 1]) == sym &&
						to_upper_sym(board[i + 2][j + 2]) == sym)
					{
						count++;
					}
				}
			}

		}
		return count;

	}


	bool is_win(const bgf::Player<char>& player) const override
	{
		if (n_moves == 24)
		{
			char sym = to_upper_sym(player.get_symbol());

			char opp_sym = (sym == 'X') ? 'O' : 'X';

			int my_count = count_three_in_a_row(sym);
			int opp_count = count_three_in_a_row(opp_sym);

			return my_count > opp_count;
		}
		return false;
	}

	bool is_lose(const bgf::Player<char>& player) const override
	{
		if (n_moves == 24)
		{
			char sym = to_upper_sym(player.get_symbol());

			char opp_sym = (sym == 'X') ? 'O' : 'X';

			int my_count = count_three_in_a_row(sym);
			int opp_count = count_three_in_a_row(opp_sym);

			return my_count < opp_count;
		}
		return false;
	}

	bool is_draw(const bgf::Player<char>& player) const override
	{
		if (n_moves == 24)
		{
			char sym = to_upper_sym(player.get_symbol());

			char opp_sym = (sym == 'X') ? 'O' : 'X';

			int my_count = count_three_in_a_row(sym);
			int opp_count = count_three_in_a_row(opp_sym);

			return my_count == opp_count;
		}
		return false;
	}



};