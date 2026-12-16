#include "NumericalUI.h"
#include "NumericalBoard.h"

NumericalUI::NumericalUI() : bgf::ConsoleUI<int>(3) {
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalUI::setup_players() {
    std::string name1 = prompt_player_name("Player 1 (Odd: 1, 3, 5, 7, 9)");
    bgf::PlayerType type1 = prompt_player_type("Player 1");

    std::string name2 = prompt_player_name("Player 2 (Even: 2, 4, 6, 8)");
    bgf::PlayerType type2 = prompt_player_type("Player 2");

    std::shared_ptr<bgf::Player<int>> p1;
    std::shared_ptr<bgf::Player<int>> p2;

    if (type1 == bgf::PlayerType::RANDOM) {
        p1 = std::make_shared<bgf::RandomPlayer<int>>(name1, 1);
    } else if (type1 == bgf::PlayerType::AI) {
        p1 = std::make_shared<NumericalSmartPlayer>(name1, 1);
    } else {
        p1 = std::make_shared<bgf::Player<int>>(name1, 1, bgf::PlayerType::HUMAN);
    }

    if (type2 == bgf::PlayerType::RANDOM) {
        p2 = std::make_shared<bgf::RandomPlayer<int>>(name2, 2);
    } else if (type2 == bgf::PlayerType::AI) {
        p2 = std::make_shared<NumericalSmartPlayer>(name2, 2);
    } else {
        p2 = std::make_shared<bgf::Player<int>>(name2, 2, bgf::PlayerType::HUMAN);
    }

    return {p1, p2};
}

std::optional<bgf::Move<int>> NumericalUI::get_human_move(const bgf::Player<int>& player) {
    int row = 0;
    int col = 0;
    int number = 0;

    std::cout << player.get_name() << " turn. Enter row (0-2), col (0-2), and number: ";
    if (!(std::cin >> row >> col >> number)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    return bgf::Move<int>(row, col, number);
}
