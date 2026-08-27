#pragma once

#include <unordered_map>
#include <vector>
#include <string>
#include <sstream>
#include <ctime>
#include <cstdlib> 
#include "hce.h"   

struct BookEntry {
    std::vector<Move> moves;
};

inline std::unordered_map<uint64_t, BookEntry> opening_book;

inline uint64_t get_board_hash(const Position& pos) {
    uint64_t hash = 0;
    hash ^= pos.white_pawn   * 0x1111111111111111ULL;
    hash ^= pos.white_knight * 0x2222222222222222ULL;
    hash ^= pos.white_bishop * 0x3333333333333333ULL;
    hash ^= pos.white_rook   * 0x4444444444444444ULL;
    hash ^= pos.white_queen  * 0x5555555555555555ULL;
    hash ^= pos.white_king   * 0x6666666666666666ULL;
    
    hash ^= pos.black_pawn   * 0x7777777777777777ULL;
    hash ^= pos.black_knight * 0x8888888888888888ULL;
    hash ^= pos.black_bishop * 0x9999999999999999ULL;
    hash ^= pos.black_rook   * 0xAAAAAAAAAAAAAAAAULL;
    hash ^= pos.black_queen  * 0xBBBBBBBBBBBBBBBBULL;
    hash ^= pos.black_king   * 0xCCCCCCCCCCCCCCCCULL;
    
    hash ^= (uint64_t)pos.castlingRights * 0xDDDDDDDDDDDDDDDDULL;
    return hash;
}

inline std::string move_to_uci(Move m) {
    std::string s = "";
    s += (char)('a' + (m.from % 8));
    s += (char)('1' + (m.from / 8));
    s += (char)('a' + (m.to % 8));
    s += (char)('1' + (m.to / 8));
    return s;
}

inline void add_book_line(Position initial_pos, const std::string& line) {
    Position current_pos = initial_pos;
    PieceColor current_color = PieceColor::WHITE;
    
    std::stringstream ss(line);
    std::string move_str;
    
    while (ss >> move_str) {
        uint64_t hash = get_board_hash(current_pos);
        
        auto moves = generate_moves(current_pos, current_color);
        Move found_move = {255, 255, 0};
        bool found = false;
        
        for (Move m : moves) {
            if (move_to_uci(m) == move_str) {
                found_move = m;
                found = true;
                break;
            }
        }
        
        if (!found) break; 
        
        bool already_exists = false;
        for (Move m : opening_book[hash].moves) {
            if (m.from == found_move.from && m.to == found_move.to) {
                already_exists = true;
                break;
            }
        }
        if (!already_exists) {
            opening_book[hash].moves.push_back(found_move);
        }
        
        Position next_pos = current_pos;
        make_move(found_move, next_pos, current_color);
        current_pos = next_pos;
        current_color = (PieceColor)((int)current_color ^ 1); 
    }
}

inline void init_opening_book(Position starting_board) {
    opening_book.clear();
    
    add_book_line(starting_board, "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5");
    add_book_line(starting_board, "e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4 d2d4 e4d6 b5c6 d7c6");
    add_book_line(starting_board, "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5c6 d7c6 e1g1 f7f6 d2d4 e5d4");
    
    add_book_line(starting_board, "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d3 d7d6 e1g1 e8g8");
    add_book_line(starting_board, "e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d4 e5d4 e1g1 f6e4 f1e1 d7d5");
    
    add_book_line(starting_board, "e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 g8f6 d4c6 b7c6 f1d3 d7d5");
    add_book_line(starting_board, "e2e4 e7e5 b1c3 g8f6 f1c4 f8c5 d2d3 d7d6 c1g5 c8e6 d1d2 b8c6");
    add_book_line(starting_board, "e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 f8g7 d2d4 d7d6 h2h4 h7h6");
    add_book_line(starting_board, "e2e4 e7e5 g1f3 d7d6 d2d4 e5d4 f3d4 g8f6 b1c3 f8e7 f1c4 e8g8");
    add_book_line(starting_board, "e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5 f1d3 f8d6");

    add_book_line(starting_board, "e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5 e7e6");
    add_book_line(starting_board, "e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7");
    add_book_line(starting_board, "e2e4 c7c5 c2c3 d7d5 e4d5 d8d5 d2d4 g8f6 g1f3 c8g4 f1e2 e7e6");
    add_book_line(starting_board, "e2e4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 d2d3 d7d6 c1e3 e7e5");
    
    add_book_line(starting_board, "e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 c2c3 b8c6 g1f3 d8b6 f1d3 c5d4");
    add_book_line(starting_board, "e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7");
    add_book_line(starting_board, "e2e4 e7e6 d2d4 d7d5 e4d5 e6d5 g1f3 f8d6 c2c4 c7c6 c1e3 g8e7");
    
    add_book_line(starting_board, "e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 c3e4 c8f5 e4g3 f5g6 h2h4 h7h6");
    add_book_line(starting_board, "e2e4 c7c6 d2d4 d7d5 e4e5 c8f5 g1f3 e7e6 f1e2 b8d7 e1g1 g8e7");
    
    add_book_line(starting_board, "e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 g1f3 f8g7 f1e2 e8g8 e1g1 c7c6");
    add_book_line(starting_board, "e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 c2c4 d5b6 e5d6 c7d6 b1c3 g7g6");
    add_book_line(starting_board, "e2e4 d7d5 e4d5 d8d5 b1c3 d5a5 d2d4 c7c6 g1f3 c8g4 f1c4 e7e6");

    
    add_book_line(starting_board, "d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7");
    add_book_line(starting_board, "d2d4 d7d5 c2c4 d5c4 e2e3 g8f6 f1c4 e7e6 g1f3 c7c5 e1g1 a7a6");
    add_book_line(starting_board, "d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8f5 e2e3 e7e6");
    add_book_line(starting_board, "d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 d5c4");
    add_book_line(starting_board, "d2d4 d7d5 c1f4 g8f6 e2e3 c7c5 c2c3 b8c6 b1d2 c5d4 e3d4 c8f5");

    add_book_line(starting_board, "d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 g1f3 c7c5");
    add_book_line(starting_board, "d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5");
    add_book_line(starting_board, "d2d4 g8f6 c2c4 g7g6 g2g3 f8g7 f1g2 d7d6 g1f3 e8g8 e1g1 b8c6");
    add_book_line(starting_board, "d2d4 g8f6 c2c4 g7g6 b1c3 d5d5 c4d5 f6d5 e2e4 d5c3 b2c3 f8g7");
    add_book_line(starting_board, "d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6");
    add_book_line(starting_board, "d2d4 f7f5 c2c4 g8f6 g2g3 g7g6 f1g2 f8g7 g1f3 e8g8 e1g1 d7d6");

    add_book_line(starting_board, "c2c4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 e2e3 e7e6 g1e2 g8e7");
    add_book_line(starting_board, "c2c4 e7e5 b1c3 g8f6 g2g3 b8c6 f1g2 f8c5 e2e3 d7d6 g1e2 e8g8");
    add_book_line(starting_board, "g1f3 d7d5 c2c4 c7c6 g2g3 g8f6 f1g2 c8g4 f3e5 c8f5 c4d5 c6d5");
}

inline bool get_book_move(const Position& pos, Move& out_move) {
    uint64_t hash = get_board_hash(pos);
    
    if (opening_book.find(hash) != opening_book.end()) {
        auto& moves = opening_book[hash].moves;
        if (!moves.empty()) {
            int random_index = rand() % moves.size();
            out_move = moves[random_index];
            return true;
        }
    }
    return false;
}