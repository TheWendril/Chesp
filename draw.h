#include <vector>

std::vector<uint64_t> game_history;
int last_irreversible_index = 0;


bool is_repetition() {
    if (game_history.size() < 4) return false;

    uint64_t current_hash = game_history.back();
    
    int repetition_count = 1;

    for (int i = game_history.size() - 3; i >= last_irreversible_index; i -= 2) {
        
        if (game_history[i] == current_hash) {
            repetition_count++;
            
            if (repetition_count >= 3) {
                return true;
            }
        }
    }
    
    return false;
}

void play_real_move(Position& pos, Move move, PieceColor stm) {
    
    bool is_pawn_move = (pos.white_pawn & (1ULL << move.from)) || (pos.black_pawn & (1ULL << move.from));
    
    uint64_t enemy_pieces = (stm == PieceColor::WHITE) ? pos.black_all : pos.white_all;
    bool is_capture = (enemy_pieces & (1ULL << move.to)) != 0;

    uint8_t old_castling = pos.castlingRights;

    make_move(move, pos, stm);

    if (is_pawn_move || is_capture || pos.castlingRights != old_castling) {
        last_irreversible_index = game_history.size(); 
    }

    uint64_t new_hash = get_board_hash(pos);
    game_history.push_back(new_hash);
}

void setup_new_game(Position& pos) {
    game_history.clear();
    last_irreversible_index = 0;
    
    game_history.push_back(get_board_hash(pos));
}