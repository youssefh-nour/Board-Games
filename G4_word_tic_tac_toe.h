#pragma once

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>
#include "BoardGame_Framework.h"

class G4_Word_tic_tac_toe : public bgf::Board<char> {
private:
    char blank = '.';
    std::unordered_set<std::string> dict;

    void load_dictionary(const std::string& filename);
    bool has_valid_word() const;

public:
    explicit G4_Word_tic_tac_toe(const std::string& dict_file = "dic.txt");

    const std::unordered_set<std::string>& get_dictionary() const;

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class G4_Word_SmartPlayer : public bgf::Player<char> {
public:
    G4_Word_SmartPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class G4_Word_tic_tac_toe_UI : public bgf::ConsoleUI<char> {
public:
    G4_Word_tic_tac_toe_UI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};