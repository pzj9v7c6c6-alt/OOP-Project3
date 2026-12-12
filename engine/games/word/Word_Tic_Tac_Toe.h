#pragma once
#include "../../BoardGame_Framework.h"
#include <cctype>
#include <unordered_set>
#include <iostream>
#include <fstream>
#include <string>

class Word_Tic_Tac_Toe : public bgf::Board<char>
{
	static char to_upper_sym(char c)
	{
		return static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
	}

private:
	std::unordered_set<std::string> dict;

public:
	Word_Tic_Tac_Toe() : Board(3, 3, '0')
	{
		Load_dic_File();
	}

	bool update_board(const bgf::Move<char>& move) override
	{
		int x = move.get_x();
		int y = move.get_y();
		char sym = to_upper_sym(move.get_symbol());
		if (in_bounds(x, y))
		{
			if (board[x][y] == '0' && n_moves != 9)
			{
				board[x][y] = sym;

				n_moves++;

				return true;
			}
			return false;
		}
		return false;
	}

	bool Load_dic_File()
	{
		dict.clear();
		std::ifstream file("dic.txt");
		if (!file.is_open())
		{
			return false;
		}

		std::string word;

		while (file >> word)
		{
			dict.insert(word);
		}

		file.close();

		return true;
	}

	bool check() const
	{
		std::string s;
		for (int i = 0; i < 3; i++)
		{
			s = { to_upper_sym(board[i][0]), to_upper_sym(board[i][1]), to_upper_sym(board[i][2]) };

			if (dict.find(s) != dict.end())
			{
				return true;
			}
			else s = "";
		}
		for (int i = 0; i < 3; i++)
		{
			s = { to_upper_sym(board[0][i]), to_upper_sym(board[1][i]), to_upper_sym(board[2][i]) };

			if (dict.find(s) != dict.end())
			{
				return true;
			}
			else s = "";
		}

		s = { to_upper_sym(board[2][0]), to_upper_sym(board[1][1]), to_upper_sym(board[0][2]) };

		if (dict.find(s) != dict.end())
		{
			return true;
		}
		else s = "";

		s = { to_upper_sym(board[0][0]), to_upper_sym(board[1][1]), to_upper_sym(board[2][2]) };

		if (dict.find(s) != dict.end())
		{
			return true;
		}

		return false;
	}

	bool is_win(const bgf::Player<char>& player) const override
	{
		return check();
	}

	bool is_lose(const bgf::Player<char>& player) const override
	{
		return false;
	}

	bool is_draw(const bgf::Player<char>& player) const override
	{
		return (n_moves == 9 && !check());
	}
};