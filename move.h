#include <iostream>
#include "bitboard.h"
#include <stdexcept>
#include "lsb.h"
#include <list>

#define MOVE_CAPTURE    0x01
#define MOVE_PROMOTION  0x02
#define MOVE_ENPASSANT  0x04
#define MOVE_CASTLING   0x08

#define PROMO_QUEEN   0x10
#define PROMO_ROOK    0x20
#define PROMO_BISHOP  0x40
#define PROMO_KNIGHT  0x80

#define WHITE_OO   1
#define WHITE_OOO  2
#define BLACK_OO   4
#define BLACK_OOO  8

u_int64_t knight_general_moves[64];
u_int64_t king_general_moves[64];
u_int64_t pawn_pushes_general_moves[2][64];
u_int64_t pawn_attack_general_moves[2][64];


typedef struct {
    u_int8_t from;
    u_int8_t to;
    u_int8_t flags;
} Move;

inline PieceType get_piece_at(u_int8_t square, const Position& pos, PieceColor pc) {
    u_int64_t mask = 1ULL << square;

    if (pc == PieceColor::WHITE) {
        if (pos.white_pawn & mask)   return PieceType::PAWN;
        if (pos.white_knight & mask) return PieceType::KNIGHT;
        if (pos.white_bishop & mask) return PieceType::BISHOP;
        if (pos.white_rook & mask)   return PieceType::ROOK;
        if (pos.white_queen & mask)  return PieceType::QUEEN;
        if (pos.white_king & mask)    return PieceType::KING;
    } else {
        if (pos.black_pawn & mask)   return PieceType::PAWN;
        if (pos.black_knight & mask) return PieceType::KNIGHT;
        if (pos.black_bishop & mask) return PieceType::BISHOP;
        if (pos.black_rook & mask)   return PieceType::ROOK;
        if (pos.black_queen & mask)  return PieceType::QUEEN;
        if (pos.black_king & mask)    return PieceType::KING;
    }

    return PieceType::NONE;
}

bool is_valid_move(Move move, Position position, PieceColor pc){

    if(pc == PieceColor::WHITE)
        if(!(position.white_all & (1ULL << move.from)))
            return false;

    else if(pc == PieceColor::BLACK)
        if(!(position.black_all & (1ULL << move.from)))
            return false;

    PieceType PieceUtilized = get_piece_at(move.from, position, pc);

    if (PieceUtilized == PieceType::PAWN) {

        u_int64_t to_mask = 1ULL << move.to;

        u_int64_t pawn_pushes  = pawn_pushes_general_moves[static_cast<int>(pc)][move.from];        
        u_int64_t pawn_attacks = pawn_attack_general_moves[static_cast<int>(pc)][move.from];

        if (!((pawn_pushes | pawn_attacks) & to_mask))
            return false;

        if (pawn_pushes & to_mask) {
            if (position.all_pieces & to_mask)
                return false;
        }

        if (pawn_attacks & to_mask) {
            if (pc == PieceColor::WHITE) {
                if (!(position.black_all & to_mask))
                    return false;
            } else {
                if (!(position.white_all & to_mask))
                    return false;
            }
        }
    }

    return true;
}

void make_move(Move move, Position& position, PieceColor pc){
        
    u_int64_t from_mask_aux = 1ULL << move.from;

    if (from_mask_aux & position.white_king)
        position.castlingRights &= ~(WHITE_OO | WHITE_OOO);
    if (move.from == 0) 
        position.castlingRights &= ~WHITE_OOO;
    if (move.from == 7) 
        position.castlingRights &= ~WHITE_OO;

    if (from_mask_aux & position.black_king)
        position.castlingRights &= ~(BLACK_OO | BLACK_OOO);
    if (move.from == 56) 
        position.castlingRights &= ~BLACK_OOO;
    if (move.from == 63) 
        position.castlingRights &= ~BLACK_OO;

    if (move.to == 0)
        position.castlingRights &= ~WHITE_OOO;
    if (move.to == 7)
        position.castlingRights &= ~WHITE_OO;
    if (move.to == 56)
        position.castlingRights &= ~BLACK_OOO;
    if (move.to == 63)
        position.castlingRights &= ~BLACK_OO;


    if ((from_mask_aux & position.white_king) &&std::abs(move.to - move.from) == 2) {
        
        if (move.to == 6)
        {
            position.white_rook &= ~(1ULL << 7);
            position.white_rook |=  (1ULL << 5);

            position.white_all &= ~(1ULL << 7);
            position.white_all |=  (1ULL << 5);

            position.all_pieces &= ~(1ULL << 7);
            position.all_pieces |=  (1ULL << 5);
        }
        else if (move.to == 2) {
            position.white_rook &= ~(1ULL << 0);
            position.white_rook |=  (1ULL << 3);

            position.white_all &= ~(1ULL << 0);
            position.white_all |=  (1ULL << 3);

            position.all_pieces &= ~(1ULL << 0);
            position.all_pieces |=  (1ULL << 3);
        }
    }

    if ((from_mask_aux & position.black_king) && std::abs(move.to - move.from) == 2) {
        if (move.to == 62)
        {
            position.black_rook &= ~(1ULL << 63);
            position.black_rook |=  (1ULL << 61);

            position.black_all &= ~(1ULL << 63);
            position.black_all |=  (1ULL << 61);

            position.all_pieces &= ~(1ULL << 63);
            position.all_pieces |=  (1ULL << 61);
        }
        else if (move.to == 58)
        {
            position.black_rook &= ~(1ULL << 56);
            position.black_rook |=  (1ULL << 59);

            position.black_all &= ~(1ULL << 56);
            position.black_all |=  (1ULL << 59);

            position.all_pieces &= ~(1ULL << 56);
            position.all_pieces |=  (1ULL << 59);
        }
    }

    if(pc == PieceColor::WHITE){
        
        u_int64_t to_mask = 1ULL << move.to;

        if (position.black_all & to_mask) {
            position.black_all    &= ~to_mask;
            position.black_pawn   &= ~to_mask;
            position.black_bishop &= ~to_mask;
            position.black_knight &= ~to_mask;
            position.black_rook   &= ~to_mask;
            position.black_queen  &= ~to_mask;
            position.black_king   &= ~to_mask; 
        }

        position.white_all &= ~(1ULL << move.from);
        position.white_all |= to_mask;

        position.all_pieces &= ~(1ULL << move.from);
        position.all_pieces |= to_mask;


        position.white_all &= ~(1ULL << move.from);
        position.white_all |= (1ULL << move.to);

        position.all_pieces &= ~(1ULL << move.from);
        position.all_pieces |= (1ULL << move.to);

        u_int64_t from_mask = 1ULL << move.from;
        int shift    = move.to - move.from;

        u_int64_t bit = position.white_pawn & from_mask;

        position.white_pawn ^= bit;
        if (shift > 0)
            position.white_pawn |= bit << shift;
        else
            position.white_pawn |= bit >> (-shift);


        bit = position.white_bishop & from_mask;

        position.white_bishop ^= bit;
        if (shift > 0)
            position.white_bishop |= bit << shift;
        else
            position.white_bishop |= bit >> (-shift);
        

        bit = position.white_king & from_mask;

        position.white_king ^= bit;
        if (shift > 0)
            position.white_king |= bit << shift;
        else
            position.white_king |= bit >> (-shift);
        

        bit = position.white_knight & from_mask;

        position.white_knight ^= bit;
        if (shift > 0)
            position.white_knight |= bit << shift;
        else
            position.white_knight |= bit >> (-shift);
               

        bit = position.white_queen & from_mask;

        position.white_queen ^= bit;
        if (shift > 0)
            position.white_queen |= bit << shift;
        else
            position.white_queen |= bit >> (-shift);
        

        bit = position.white_rook & from_mask;

        position.white_rook ^= bit;
        if (shift > 0)
            position.white_rook |= bit << shift;
        else
            position.white_rook |= bit >> (-shift);
                
    }
    else if(pc == PieceColor::BLACK){

        u_int64_t to_mask = 1ULL << move.to;

        if (position.white_all & to_mask) {
            position.white_all    &= ~to_mask;
            position.white_pawn   &= ~to_mask;
            position.white_bishop &= ~to_mask;
            position.white_knight &= ~to_mask;
            position.white_rook   &= ~to_mask;
            position.white_queen  &= ~to_mask;
            position.white_king   &= ~to_mask;
        }

        position.black_all &= ~(1ULL << move.from);
        position.black_all |= to_mask;

        position.all_pieces &= ~(1ULL << move.from);
        position.all_pieces |= to_mask;

        position.black_all &= ~(1ULL << move.from);
        position.black_all |= (1ULL << move.to);

        position.all_pieces &= ~(1ULL << move.from);
        position.all_pieces |= (1ULL << move.to);


        u_int64_t from_mask = 1ULL << move.from;
        int shift    = move.to - move.from;

        u_int64_t bit = position.black_pawn & from_mask;

        position.black_pawn ^= bit;
        if (shift > 0)
            position.black_pawn |= bit << shift;
        else
            position.black_pawn |= bit >> (-shift);
        

        bit = position.black_bishop & from_mask;

        position.black_bishop ^= bit;
        if (shift > 0)
            position.black_bishop |= bit << shift;
        else
            position.black_bishop |= bit >> (-shift);
        

        bit = position.black_king & from_mask;

        position.black_king ^= bit;
        if (shift > 0)
            position.black_king |= bit << shift;
        else
            position.black_king |= bit >> (-shift);
        

        bit = position.black_knight & from_mask;

        position.black_knight ^= bit;
        if (shift > 0)
            position.black_knight |= bit << shift;
        else
            position.black_knight |= bit >> (-shift);
        

        bit = position.black_queen & from_mask;

        position.black_queen ^= bit;
        if (shift > 0)
            position.black_queen |= bit << shift;
        else
            position.black_queen |= bit >> (-shift);
        

        bit = position.black_rook & from_mask;

        position.black_rook ^= bit;
        if (shift > 0)
            position.black_rook |= bit << shift;
        else
            position.black_rook |= bit >> (-shift);
        
    }


    if (move.flags == PROMO_QUEEN) {
        if (pc == PieceColor::WHITE) {
            position.white_pawn &= ~(1ULL << move.to);
            position.white_queen |= (1ULL << move.to);
            position.white_all   |= (1ULL << move.to);
        } 
        else {
            position.black_pawn &= ~(1ULL << move.to);
            position.black_queen |= (1ULL << move.to);
            position.black_all   |= (1ULL << move.to);
        }
    }
}

u_int64_t bishop_attacks(int sq, u_int64_t occupancy) {

    u_int64_t FILE_A = 0x0101010101010101ULL;
    u_int64_t FILE_H = 0x8080808080808080ULL;
    u_int64_t RANK_1 = 0x00000000000000FFULL;
    u_int64_t RANK_8 = 0xFF00000000000000ULL;

    u_int64_t attacks = 0ULL;
    u_int64_t b = 1ULL << sq;
    u_int64_t temp;

    temp = b;
    while (!(temp & (FILE_H | RANK_8))) {
        temp <<= 9;
        attacks |= temp;
        if (temp & occupancy) break;
    }

    temp = b;
    while (!(temp & (FILE_A | RANK_8))) {
        temp <<= 7;
        attacks |= temp;
        if (temp & occupancy) break;
    }

    temp = b;
    while (!(temp & (FILE_H | RANK_1))) {
        temp >>= 7;
        attacks |= temp;
        if (temp & occupancy) break;
    }

    temp = b;
    while (!(temp & (FILE_A | RANK_1))) {
        temp >>= 9;
        attacks |= temp;
        if (temp & occupancy) break;
    }

    return attacks;
}

u_int64_t rook_attacks(int sq, u_int64_t occupancy) {

    u_int64_t FILE_A = 0x0101010101010101ULL;
    u_int64_t FILE_H = 0x8080808080808080ULL;
    u_int64_t RANK_1 = 0x00000000000000FFULL;
    u_int64_t RANK_8 = 0xFF00000000000000ULL;

    u_int64_t attacks = 0ULL;
    u_int64_t b = 1ULL << sq;
    u_int64_t temp;

    temp = b;
    while (!(temp & RANK_8)) {
        temp <<= 8;
        attacks |= temp;
        if (temp & occupancy) break;
    }

    temp = b;
    while (!(temp & RANK_1)) {
        temp >>= 8;
        attacks |= temp;
        if (temp & occupancy) break;
    }

    temp = b;
    while (!(temp & FILE_H)) {
        temp <<= 1;
        attacks |= temp;
        if (temp & occupancy) break;
    }

    temp = b;
    while (!(temp & FILE_A)) {
        temp >>= 1;
        attacks |= temp;
        if (temp & occupancy) break;
    }

    return attacks;
}

u_int64_t queen_attacks(int sq, u_int64_t occupancy) {
    return bishop_attacks(sq, occupancy) |
           rook_attacks(sq, occupancy);
}

void generate_pawn_pushes_general_moves() {
        
    const u_int64_t RANK_1 = 0x00000000000000FFULL;
    const u_int64_t RANK_8 = 0xFF00000000000000ULL;
    const u_int64_t RANK_2 = 0x000000000000FF00ULL; 
    const u_int64_t RANK_7 = 0x00FF000000000000ULL; 

    for (int square = 0; square < 64; square++) {
        u_int64_t b = 1ULL << square;
        
        u_int64_t white_attacks = 0ULL;
        
        u_int64_t push_1_white = b << 8;
        
        if (!(b & RANK_8)) {
             white_attacks |= push_1_white;
        }

        if (b & RANK_2) {
            white_attacks |= (b << 16);
        }
        
        pawn_pushes_general_moves[0][square] = white_attacks;


        u_int64_t black_attacks = 0ULL;

        u_int64_t push_1_black = b >> 8;

        if (!(b & RANK_1)) {
            black_attacks |= push_1_black;
        }

        if (b & RANK_7) {
            black_attacks |= (b >> 16);
        }
        
        pawn_pushes_general_moves[1][square] = black_attacks;
    }
}

void generate_pawn_attack_general_moves() {

    const u_int64_t FILE_A = 0x0101010101010101ULL;
    const u_int64_t FILE_H = 0x8080808080808080ULL;

    for (int square = 0; square < 64; square++) {
        u_int64_t b = 1ULL << square;

        u_int64_t white_attacks = 0ULL;

        if (!(b & FILE_A))
            white_attacks |= (b << 7);

        if (!(b & FILE_H))
            white_attacks |= (b << 9);

        pawn_attack_general_moves[0][square] = white_attacks;

        u_int64_t black_attacks = 0ULL;

        if (!(b & FILE_A))
            black_attacks |= (b >> 9);

        if (!(b & FILE_H))
            black_attacks |= (b >> 7);

        pawn_attack_general_moves[1][square] = black_attacks;
    }
}

void generate_king_attacks() {
    
    const u_int64_t NotAFile = 0xfefefefefefefefeULL;
    const u_int64_t NotHFile = 0x7f7f7f7f7f7f7f7fULL;

    for (int square = 0; square < 64; square++) {
        u_int64_t b = 1ULL << square;
        u_int64_t attacks = 0ULL;

        attacks |= (b << 1) & NotAFile;  
        attacks |= (b << 9) & NotAFile;  
        attacks |= (b >> 7) & NotAFile;  

        attacks |= (b >> 1) & NotHFile;  
        attacks |= (b << 7) & NotHFile;  
        attacks |= (b >> 9) & NotHFile;  
        
        attacks |= (b << 8);  
        attacks |= (b >> 8);  

        king_general_moves[square] = attacks;
    }
}

void generate_knight_attacks() {
    
    const u_int64_t NotAFile = 0xfefefefefefefefeULL;
    const u_int64_t NotHFile = 0x7f7f7f7f7f7f7f7fULL;
    const u_int64_t NotABFile = 0xfcfcfcfcfcfcfcfcULL; 
    const u_int64_t NotHGFile = 0x3f3f3f3f3f3f3f3fULL;

    for (int square = 0; square < 64; square++) {
        u_int64_t b = 1ULL << square;
        u_int64_t attacks = 0ULL;

        attacks |= (b << 17) & NotAFile;
        attacks |= (b >> 17) & NotHFile; 
        
        attacks |= (b << 15) & NotHFile;
        attacks |= (b >> 15) & NotAFile;
        
        attacks |= (b << 10) & NotABFile;
        attacks |= (b >> 10) & NotHGFile; 
        
        attacks |= (b << 6) & NotHGFile;
        attacks |= (b >> 6) & NotABFile;

        knight_general_moves[square] = attacks;
    }
}

u_int8_t algebraicToIndex(const std::string& square) {
    if (square.length() != 2)
        throw std::invalid_argument("Casa inválida");

    char fileChar = square[0]; 
    char rankChar = square[1]; 

    if (fileChar < 'a' || fileChar > 'h' ||
        rankChar < '1' || rankChar > '8')
        throw std::invalid_argument("Casa inválida");

    int file = fileChar - 'a';   
    int rank = rankChar - '1';   

    return file + rank * 8;
}

bool is_square_attacked(const Position& position, int square, PieceColor attacker) {
    
    uint64_t target = 1ULL << square;

    uint64_t pawns =
        attacker == PieceColor::WHITE
            ? position.white_pawn
            : position.black_pawn;

    while (pawns) {

        int sq = pop_lsb(pawns);
        if (pawn_attack_general_moves[(int)attacker][sq] & target)
            return true;
    }

    uint64_t knights =
        attacker == PieceColor::WHITE
            ? position.white_knight
            : position.black_knight;

    while (knights) {

        int sq = pop_lsb(knights);

        if (knight_general_moves[sq] & target)
            return true;
    }

    uint64_t bishops =
        attacker == PieceColor::WHITE
            ? position.white_bishop
            : position.black_bishop;

    while (bishops) {
        int sq = pop_lsb(bishops);

        if (bishop_attacks(sq, position.all_pieces) & target)
            return true;
    }

    uint64_t rooks =
        attacker == PieceColor::WHITE
            ? position.white_rook
            : position.black_rook;

    while (rooks) {

        int sq = pop_lsb(rooks);

        if (rook_attacks(sq, position.all_pieces) & target)
            return true;
    }

    uint64_t queens =
        attacker == PieceColor::WHITE
            ? position.white_queen
            : position.black_queen;

    while (queens) {

        int sq = pop_lsb(queens);

        if (queen_attacks(sq, position.all_pieces) & target)
            return true;
    }

    uint64_t king =
        attacker == PieceColor::WHITE
            ? position.white_king
            : position.black_king;

    int king_sq = __builtin_ctzll(king);

    if (king_general_moves[king_sq] & target)
        return true;

    return false;
}

bool is_king_in_check(const Position& position, PieceColor pc) {
    
    int king_sq;

    if (pc == PieceColor::WHITE)
        king_sq = __builtin_ctzll(position.white_king);
    else
        king_sq = __builtin_ctzll(position.black_king);

    PieceColor enemy =
        (pc == PieceColor::WHITE)
            ? PieceColor::BLACK
            : PieceColor::WHITE;

    return is_square_attacked(position, king_sq, enemy);
}

std::list<Move> select_legal_moves(Position position, std::list<Move> moves, PieceColor pc) {
    std::list<Move> legal_moves;

    for (const Move move : moves) {

        Position child = position;

        u_int64_t from_mask = 1ULL << static_cast<int>(move.from);
        u_int64_t to_mask   = 1ULL << static_cast<int>(move.to);

        int square = move.from;
        
        if (pc == PieceColor::WHITE && (child.white_pawn & from_mask)) {
            int delta = move.to - move.from;

            if (delta == 8)
            {
                if (child.all_pieces & to_mask)
                    continue;
            }

            else if (delta == 16)
            {
                uint64_t middle = 1ULL << (move.from + 8);

                if ((child.all_pieces & middle) ||
                    (child.all_pieces & to_mask))
                    continue;
            }

            else if (delta == 7 || delta == 9)
            {
                if (!(child.black_all & to_mask))
                    continue;
            }
        }

        if (pc == PieceColor::BLACK && (child.black_pawn & from_mask)) {
            int delta = move.from - move.to;

            if (delta == 8)
            {
                if (child.all_pieces & to_mask)
                    continue;
            }

            else if (delta == 16)
            {
                uint64_t middle = 1ULL << (move.from - 8);

                if ((child.all_pieces & middle) || (child.all_pieces & to_mask))
                    continue;
            }

            else if (delta == 7 || delta == 9)
            {
                if (!(child.white_all & to_mask))
                    continue;
            }
        }

        if (move.flags == MOVE_CASTLING) {

            if (move.from == 4 && move.to == 6)
            {
                if (!(child.castlingRights & WHITE_OO))
                    continue;

                if (!(child.white_rook & (1ULL << 7)))
                    continue;

                if (child.all_pieces &
                    ((1ULL << 5) | (1ULL << 6)))
                    continue;

                if (is_square_attacked(child, 4, PieceColor::BLACK) ||
                    is_square_attacked(child, 5, PieceColor::BLACK) ||
                    is_square_attacked(child, 6, PieceColor::BLACK))
                    continue;
            }

            else if (move.from == 4 && move.to == 2)
            {
                if (!(child.castlingRights & WHITE_OOO))
                    continue;

                if (!(child.white_rook & (1ULL << 0)))
                    continue;

                if (child.all_pieces &
                    ((1ULL << 1) |
                     (1ULL << 2) |
                     (1ULL << 3)))
                    continue;

                if (is_square_attacked(child, 4, PieceColor::BLACK) ||
                    is_square_attacked(child, 3, PieceColor::BLACK) ||
                    is_square_attacked(child, 2, PieceColor::BLACK))
                    continue;
            }

            else if (move.from == 60 && move.to == 62)
            {
                if (!(child.castlingRights & BLACK_OO))
                    continue;

                if (!(child.black_rook & (1ULL << 63)))
                    continue;

                if (child.all_pieces &
                    ((1ULL << 61) |
                     (1ULL << 62)))
                    continue;

                if (is_square_attacked(child, 60, PieceColor::WHITE) ||
                    is_square_attacked(child, 61, PieceColor::WHITE) ||
                    is_square_attacked(child, 62, PieceColor::WHITE))
                    continue;
            }

            else if (move.from == 60 && move.to == 58)
            {
                if (!(child.castlingRights & BLACK_OOO))
                    continue;

                if (!(child.black_rook & (1ULL << 56)))
                    continue;

                if (child.all_pieces &
                    ((1ULL << 57) |
                     (1ULL << 58) |
                     (1ULL << 59)))
                    continue;

                if (is_square_attacked(child, 60, PieceColor::WHITE) ||
                    is_square_attacked(child, 59, PieceColor::WHITE) ||
                    is_square_attacked(child, 58, PieceColor::WHITE))
                    continue;
            }
        }
        
        try {
            make_move(move, child, pc);
        }
        catch (const std::exception& e) {
            continue;
        }

        uint64_t own_pieces = (pc == PieceColor::WHITE) ? position.white_all : position.black_all;

        if (!is_king_in_check(child, pc) && !((1ULL << move.to) & own_pieces)) {
            legal_moves.push_back(move);
        }

    }

    return legal_moves;
}

std::list<Move> generate_moves(Position position, PieceColor pc) {

    std::list<Move> pseudo_white_moves{};
    std::list<Move> pseudo_black_moves{};

    Position aux = position;

    if (pc == PieceColor::WHITE) {

        while (aux.white_pawn) {

            int from = pop_lsb(aux.white_pawn);

            uint64_t moves =
                pawn_pushes_general_moves[0][from];

            uint64_t temp = moves;

            while (temp) {
                int to = pop_lsb(temp);

                Move move{};

                if (to >= 56 && to <= 63) { 
                    move.from = from;
                    move.to   = to;
                    move.flags = PROMO_QUEEN;
                } else {
                    move.from = from;
                    move.to   = to;
                }

                pseudo_white_moves.push_back(move);
            }

            uint64_t attacks = pawn_attack_general_moves[0][from];

            uint64_t attack_temp = attacks;

            while (attack_temp) {

                int to = pop_lsb(attack_temp);

                uint64_t to_bb = 1ULL << to;

                if (aux.black_all & to_bb) {

                    Move move{};
                    move.from = from;
                    move.to   = to;

                    pseudo_white_moves.push_back(move);
                }
            }

        }

        while (aux.white_knight) {

            int from = pop_lsb(aux.white_knight);

            uint64_t moves =
                knight_general_moves[from];

            uint64_t temp = moves;

            while (temp) {
                int to = pop_lsb(temp);
                
                Move move{};
                move.from = from;
                move.to   = to;
                pseudo_white_moves.push_back(move);
            }

        }

        while (aux.white_king) {

            int from = pop_lsb(aux.white_king);

            uint64_t moves =
                king_general_moves[from];

            uint64_t temp = moves;

            while (temp) {
                int to = pop_lsb(temp);
                
                Move move{};
                move.from = from;
                move.to   = to;
                pseudo_white_moves.push_back(move);
            }

            if(from == 4){
                Move move{};
                move.from  = from;
                move.to    = 6;
                move.flags = MOVE_CASTLING;
                
                pseudo_white_moves.push_back(move);
                
                move.from = from;
                move.to = 2;
                move.flags = MOVE_CASTLING;

                pseudo_white_moves.push_back(move);
            }

        }

        while (aux.white_queen) {

            int from = pop_lsb(aux.white_queen);

            uint64_t moves = queen_attacks(from, aux.all_pieces);

            uint64_t temp = moves;

            while (temp) {
                int to = pop_lsb(temp);
                
                Move move{};
                move.from = from;
                move.to   = to;
                pseudo_white_moves.push_back(move);
            }

        }


        while (aux.white_bishop) {

            int from = pop_lsb(aux.white_bishop);

            uint64_t moves = bishop_attacks(from, aux.all_pieces);

            uint64_t temp = moves;

            while (temp) {
                int to = pop_lsb(temp);
                
                Move move{};
                move.from = from;
                move.to   = to;
                pseudo_white_moves.push_back(move);
            }

        }

        while (aux.white_rook) {

            int from = pop_lsb(aux.white_rook);

            uint64_t moves = rook_attacks(from, aux.all_pieces);

            uint64_t temp = moves;

            while (temp) {
                int to = pop_lsb(temp);
                
                Move move{};
                move.from = from;
                move.to   = to;
                pseudo_white_moves.push_back(move);
            }

        }
        return select_legal_moves(position, pseudo_white_moves, pc);
    }
    else {

        while (aux.black_pawn) {

            int from = pop_lsb(aux.black_pawn);

            uint64_t moves =
                pawn_pushes_general_moves[1][from];

            uint64_t temp = moves;

            while (temp) {
                int to = pop_lsb(temp);
                
                Move move{};

                if (to >= 0 && to <= 7) { 
                    move.from = from;
                    move.to   = to;
                    move.flags = PROMO_QUEEN;
                } else {
                    move.from = from;
                    move.to   = to;
                }

                pseudo_black_moves.push_back(move);
            }

            uint64_t attacks = pawn_attack_general_moves[1][from];

            uint64_t attack_temp = attacks;

            while (attack_temp) {

                int to = pop_lsb(attack_temp);

                uint64_t to_bb = 1ULL << to;

                if (aux.white_all & to_bb) {

                    Move move{};
                    move.from = from;
                    move.to   = to;

                    pseudo_black_moves.push_back(move);
                }
            }

        }

        while (aux.black_knight) {

            int from = pop_lsb(aux.black_knight);

            uint64_t moves =
                knight_general_moves[from];

            uint64_t temp = moves;

            while (temp) {
                int to = pop_lsb(temp);
                
                Move move{};
                move.from = from;
                move.to   = to;
                pseudo_black_moves.push_back(move);
            }

        }

        while (aux.black_king) {

            int from = pop_lsb(aux.black_king);

            uint64_t moves =
                king_general_moves[from];

            uint64_t temp = moves;

            while (temp) {
                int to = pop_lsb(temp);
                
                Move move{};
                move.from = from;
                move.to   = to;
                pseudo_black_moves.push_back(move);
            }

            if(from == 60){
                Move move{};
                move.from  = from;
                move.to    = 62;
                move.flags = MOVE_CASTLING;
                
                pseudo_black_moves.push_back(move);
                
                move.from = from;
                move.to = 58;
                move.flags = MOVE_CASTLING;

                pseudo_black_moves.push_back(move);
            }

        }

        while (aux.black_queen) {

            int from = pop_lsb(aux.black_queen);

            uint64_t moves = queen_attacks(from, aux.all_pieces);

            uint64_t temp = moves;

            while (temp) {
                int to = pop_lsb(temp);
                
                Move move{};
                move.from = from;
                move.to   = to;
                pseudo_black_moves.push_back(move);
            }

        }


        while (aux.black_bishop) {

            int from = pop_lsb(aux.black_bishop);

            uint64_t moves = bishop_attacks(from, aux.all_pieces);

            uint64_t temp = moves;

            while (temp) {
                int to = pop_lsb(temp);
                
                Move move{};
                move.from = from;
                move.to   = to;
                pseudo_black_moves.push_back(move);
            }

        }

        while (aux.black_rook) {

            int from = pop_lsb(aux.black_rook);

            uint64_t moves = rook_attacks(from, aux.all_pieces);

            uint64_t temp = moves;

            while (temp) {
                int to = pop_lsb(temp);
                
                Move move{};
                move.from = from;
                move.to   = to;
                pseudo_black_moves.push_back(move);
            }

        }
        return select_legal_moves(position, pseudo_black_moves, pc);        
    }
}