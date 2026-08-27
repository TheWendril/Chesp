#include "analysis.h"

int main(){

    Position initial_position;

    initial_position.white_pawn   = 0x000000000000FF00ULL;
    initial_position.white_rook  = 0x0000000000000081ULL;
    initial_position.white_knight = 0x0000000000000042ULL;
    initial_position.white_bishop = 0x0000000000000024ULL;
    initial_position.white_queen  = 0x0000000000000008ULL;
    initial_position.white_king   = 0x0000000000000010ULL;
    initial_position.white_all    = initial_position.white_pawn | 
                                    initial_position.white_rook | 
                                    initial_position.white_knight | 
                                    initial_position.white_bishop | 
                                    initial_position.white_queen | 
                                    initial_position.white_king;

    initial_position.black_pawn   = 0x00FF000000000000ULL;
    initial_position.black_rook  = 0x8100000000000000ULL;
    initial_position.black_knight = 0x4200000000000000ULL;
    initial_position.black_bishop = 0x2400000000000000ULL;
    initial_position.black_queen  = 0x0800000000000000ULL;
    initial_position.black_king   = 0x1000000000000000ULL;
    initial_position.black_all    = initial_position.black_pawn | 
                                    initial_position.black_rook | 
                                    initial_position.black_knight | 
                                    initial_position.black_bishop | 
                                    initial_position.black_queen | 
                                    initial_position.black_king;

    initial_position.all_pieces = initial_position.white_all | initial_position.black_all;

    generate_knight_attacks();
    generate_king_attacks();
    generate_pawn_pushes_general_moves();
    generate_pawn_attack_general_moves();

    PieceColor currentPiece{0};
    GameResult winner{};

    srand(static_cast<unsigned int>(time(NULL)));
    init_opening_book(initial_position);
    setup_new_game(initial_position);

    while (true) {

        if (is_repetition()) {
            winner = GameResult::DRAW;
            std::cout << "Empate por Tríplice Repetição!" << std::endl;
            break;
        }

        Move best_move;

        if (currentPiece == PieceColor::WHITE) {
            std::cout << "\nMOVIMENTOS DAS BRANCAS\n\n";
            
            std::string from = "";
            std::string to = "";

            std::cout << "From: ";
            std::cin >> from;
            std::cout << "To: ";
            std::cin >> to;


            best_move = {}; //find_best_move(initial_position, currentPiece, 5);
            best_move.from = algebraicToIndex(from);
            best_move.to = algebraicToIndex(to);

            if (best_move.from == 255 && best_move.to == 255) {
                winner = GameResult::BLACK;
                break;
            }
        }
        else if (currentPiece == PieceColor::BLACK) {
            std::cout << "\nMOVIMENTOS DAS PRETAS\n\n";
            best_move = find_best_move(initial_position, currentPiece, 7);
            if (best_move.from == 255 && best_move.to == 255) {
                winner = GameResult::WHITE;
                break;
            }
        }

        bool is_pawn_move = (initial_position.white_pawn & (1ULL << best_move.from)) || 
                            (initial_position.black_pawn & (1ULL << best_move.from));
                            
        uint64_t enemy_pieces = (currentPiece == PieceColor::WHITE) ? initial_position.black_all : initial_position.white_all;
        bool is_capture = (enemy_pieces & (1ULL << best_move.to)) != 0;

        make_move(best_move, initial_position, currentPiece);

        if (is_pawn_move || is_capture) {
            last_irreversible_index = game_history.size();
        }

        game_history.push_back(get_board_hash(initial_position));


        print_board(initial_position);
        std::cout << "EVAL " << (currentPiece == PieceColor::WHITE ? "BRANCAS" : "PRETAS") 
                  << ": " << eval(initial_position, currentPiece) << std::endl;
        
        currentPiece = currentPiece == PieceColor::WHITE ? PieceColor::BLACK : PieceColor::WHITE;

    }

    std::cout << "Resultado: " << (int)winner << "!!!" << std::endl;
 
return 0;
}
