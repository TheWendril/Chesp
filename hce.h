#include <cstdint>
#include "move.h"
#include "psqt.h"

extern uint64_t knight_general_moves[64];
extern uint64_t king_general_moves[64];
extern uint64_t pawn_pushes_general_moves[2][64];
extern uint64_t pawn_attack_general_moves[2][64];

extern uint64_t bishop_attacks(int sq, uint64_t occupancy);
extern uint64_t rook_attacks(int sq, uint64_t occupancy);
extern uint64_t queen_attacks(int sq, uint64_t occupancy);

#define GET_PAWNS(pos, c)   ((c) == PieceColor::WHITE ? (pos).white_pawn   : (pos).black_pawn)
#define GET_KNIGHTS(pos, c) ((c) == PieceColor::WHITE ? (pos).white_knight : (pos).black_knight)
#define GET_BISHOPS(pos, c) ((c) == PieceColor::WHITE ? (pos).white_bishop : (pos).black_bishop)
#define GET_ROOKS(pos, c)   ((c) == PieceColor::WHITE ? (pos).white_rook   : (pos).black_rook)
#define GET_QUEENS(pos, c)  ((c) == PieceColor::WHITE ? (pos).white_queen  : (pos).black_queen)
#define GET_KINGS(pos, c)   ((c) == PieceColor::WHITE ? (pos).white_king   : (pos).black_king)

#define GET_OCC_COLOR(pos, c) ((c) == PieceColor::WHITE ? (pos).white_all : (pos).black_all)
#define GET_OCC_ALL(pos)      ((pos).all_pieces)

#define GET_KING_SQ(pos, c)       (__builtin_ctzll(GET_KINGS(pos, c)))
#define GET_PIECE_CNT(pos, c, pt) (__builtin_popcountll(get_piece_bb(pos, c, pt)))

#define IS_PIECE(pos, c, pt, sq)  ((get_piece_bb(pos, c, pt) & (1ULL << (sq))) != 0)
#define IS_EMPTY(pos, sq)         (((pos).all_pieces & (1ULL << (sq))) == 0)

#define GET_MAT_PAWN(pos, c)  (GET_PIECE_CNT(pos, c, PieceType::PAWN) * e.PIECE_VALUE[(int)PieceType::PAWN])
#define GET_MAT_PIECE(pos, c) ( \
    GET_PIECE_CNT(pos, c, PieceType::KNIGHT) * e.PIECE_VALUE[(int)PieceType::KNIGHT] + \
    GET_PIECE_CNT(pos, c, PieceType::BISHOP) * e.PIECE_VALUE[(int)PieceType::BISHOP] + \
    GET_PIECE_CNT(pos, c, PieceType::ROOK)   * e.PIECE_VALUE[(int)PieceType::ROOK] + \
    GET_PIECE_CNT(pos, c, PieceType::QUEEN)  * e.PIECE_VALUE[(int)PieceType::QUEEN] )

struct EvalWeights {
    int TEMPO = 10;
    int BISHOP_PAIR = 30;
    int P_KNIGHT_PAIR = 10;
    int P_ROOK_PAIR = 10;
    int PIECE_VALUE[6] = { 20000, 900, 500, 330, 320, 100 };
    
    int P_KNIGHT_TRAPPED_A8 = 50;
    int P_KNIGHT_TRAPPED_A7 = 50;
    int P_C3_KNIGHT = 20;
    int P_BISHOP_TRAPPED_A7 = 50;
    int P_BISHOP_TRAPPED_A6 = 50;
    int RETURNING_BISHOP = 10;
    int P_BLOCK_CENTRAL_PAWN = 20;
    int P_KING_BLOCKS_ROOK = 20;

    int SHIELD_1 = 10;
    int SHIELD_2 = 5;

    int ROOK_OPEN = 20;
    int ROOK_HALF = 10;

    int passed_pawn[2][64] = {{0}};
    int protected_passer[2][64] = {{0}};
    int weak_pawn[2][64] = {{0}};

    int MG_CENTER_PAWN = 55;
    int EG_CENTER_PAWN = 30;
    
    int MG_PHALANX_BONUS = 40; 
    
    int MG_EXT_CENTER_KNIGHT = 25;
    int MG_EXT_CENTER_BISHOP = 15;
    
    int MG_BISHOP_CENTER_CTRL = 10;
    int MG_KNIGHT_CENTER_CTRL = 10;
    
    int MG_ROOK_CENTER_FILE = 20;
    int EG_ROOK_CENTER_FILE = 10;

    int UNDEVELOPED_MINOR = 15; 
    int CONNECTED_ROOKS = 30;   
    int CENTER_PAWN = 50;       
    int EXT_CENTER_MINOR = 10;  

    int CASTLED_BONUS = 30;
    int LOST_CASTLING_RIGHTS = -60;
};

inline const EvalWeights e; 

constexpr u_int64_t MASK_CENTER      = 0x0000001818000000ULL; 
constexpr u_int64_t MASK_EXT_CENTER  = 0x00003C3C3C3C0000ULL; 
constexpr u_int64_t MASK_CENTER_FILES = 0x0018181818181800ULL; 

constexpr u_int64_t MASK_W_MINOR_START = 0x0000000000000066ULL;
constexpr u_int64_t MASK_B_MINOR_START = 0x6600000000000000ULL;

inline const int knight_adj[9] = { -20, -16, -12, -8, -4,  0,  4,  8, 12 };
inline const int rook_adj[9] =   {  15,  12,   9,  6,  3,  0, -3, -6, -9 };

inline const int SafetyTable[100] = {
  0,  0,   1,   2,   3,   5,   7,   9,  12,  15,
  18,  22,  26,  30,  35,  39,  44,  50,  56,  62,
  68,  75,  82,  85,  89,  97, 105, 113, 122, 131,
  140, 150, 169, 180, 191, 202, 213, 225, 237, 248,
  260, 272, 283, 295, 307, 319, 330, 342, 354, 366,
  377, 389, 401, 412, 424, 436, 448, 459, 471, 483,
  494, 500, 500, 500, 500, 500, 500, 500, 500, 500
};

struct eval_vector {
    int gamePhase;
    int mgMob[2];
    int egMob[2];
    int attCnt[2];
    int attWeight[2];
    int kingShield[2];
    int MaterialAdjustement[2];
    int Blockages[2];
    int PositionalThemes[2];
};

inline eval_vector v;

inline int popcount(uint64_t bb) {
    return __builtin_popcountll(bb);
}

inline int poplsb(uint64_t& bb) {
    int sq = __builtin_ctzll(bb);
    bb &= bb - 1;
    return sq;
}

inline uint64_t get_file_mask(int sq) {
    return 0x0101010101010101ULL << (sq % 8);
}

inline uint64_t get_adjacent_files_mask(int sq) {
    int col = sq % 8;
    uint64_t mask = 0;
    if (col > 0) mask |= (0x0101010101010101ULL << (col - 1));
    if (col < 7) mask |= (0x0101010101010101ULL << (col + 1));
    return mask;
}

inline uint64_t get_king_zone(int king_sq) {
    return king_general_moves[king_sq] | (1ULL << king_sq);
}

int evalPawnStructure(Position& pos);
int EvalPawn(Position& pos, int sq, PieceColor side);
int isPawnSupported(Position& pos, int sq, PieceColor side);
void blockedPieces(Position& pos);
int wKingShield(Position& pos);
int bKingShield(Position& pos);
void EvalKnight(Position& pos, int sq, PieceColor side);
void EvalBishop(Position& pos, int sq, PieceColor side);
void EvalRook(Position& pos, int sq, PieceColor side);
void EvalQueen(Position& pos, int sq, PieceColor side);

int eval(Position& pos, PieceColor stm) {
    int result = 0, mgScore = 0, egScore = 0;
    PieceColor stronger, weaker;
    PieceColor c_stm = stm;

    v.gamePhase = 0;
    v.mgMob[(int)PieceColor::WHITE] = v.mgMob[(int)PieceColor::BLACK] = 0;
    v.egMob[(int)PieceColor::WHITE] = v.egMob[(int)PieceColor::BLACK] = 0;
    v.attCnt[(int)PieceColor::WHITE] = v.attCnt[(int)PieceColor::BLACK] = 0;
    v.attWeight[(int)PieceColor::WHITE] = v.attWeight[(int)PieceColor::BLACK] = 0;
    v.MaterialAdjustement[(int)PieceColor::WHITE] = v.MaterialAdjustement[(int)PieceColor::BLACK] = 0;
    v.Blockages[(int)PieceColor::WHITE] = v.Blockages[(int)PieceColor::BLACK] = 0;
    v.PositionalThemes[(int)PieceColor::WHITE] = v.PositionalThemes[(int)PieceColor::BLACK] = 0;
    
    v.kingShield[(int)PieceColor::WHITE] = v.kingShield[(int)PieceColor::BLACK] = 0;

    mgScore = GET_MAT_PIECE(pos, PieceColor::WHITE) + GET_MAT_PAWN(pos, PieceColor::WHITE)
            - GET_MAT_PIECE(pos, PieceColor::BLACK) - GET_MAT_PAWN(pos, PieceColor::BLACK);
            
    egScore = mgScore; 

    for (int c = 0; c <= 1; c++) {
        PieceColor color = static_cast<PieceColor>(c);
        int sign = (color == PieceColor::WHITE) ? 1 : -1;

        for (int pt = 0; pt <= 5; pt++) {
            PieceType piece = static_cast<PieceType>(pt);
            mgScore += sign * get_psqt_score(pos, color, piece, false); 
            egScore += sign * get_psqt_score(pos, color, piece, true);  
        }
    }

    int w_king_sq = GET_KING_SQ(pos, PieceColor::WHITE);
    if (w_king_sq == 6 || w_king_sq == 2) {
        mgScore += e.CASTLED_BONUS;
    } 
    else if ((pos.castlingRights & (WHITE_OO | WHITE_OOO)) == 0) {
        mgScore += e.LOST_CASTLING_RIGHTS;
    }

    int b_king_sq = GET_KING_SQ(pos, PieceColor::BLACK);
    if (b_king_sq == 62 || b_king_sq == 58) {
        mgScore -= e.CASTLED_BONUS;
    } 
    else if ((pos.castlingRights & (BLACK_OO | BLACK_OOO)) == 0) {
        mgScore -= e.LOST_CASTLING_RIGHTS;
    }

    v.kingShield[(int)PieceColor::WHITE] = wKingShield(pos);
    
    v.kingShield[(int)PieceColor::BLACK] = bKingShield(pos);
    blockedPieces(pos);
    mgScore += (v.kingShield[(int)PieceColor::WHITE] - v.kingShield[(int)PieceColor::BLACK]);

    if (c_stm == PieceColor::WHITE) result += e.TEMPO;
    else                  result -= e.TEMPO;

    if (GET_PIECE_CNT(pos, PieceColor::WHITE, PieceType::BISHOP) > 1) result += e.BISHOP_PAIR;
    if (GET_PIECE_CNT(pos, PieceColor::BLACK, PieceType::BISHOP) > 1) result -= e.BISHOP_PAIR;
    if (GET_PIECE_CNT(pos, PieceColor::WHITE, PieceType::KNIGHT) > 1) result -= e.P_KNIGHT_PAIR;
    if (GET_PIECE_CNT(pos, PieceColor::BLACK, PieceType::KNIGHT) > 1) result += e.P_KNIGHT_PAIR;
    if (GET_PIECE_CNT(pos, PieceColor::WHITE, PieceType::ROOK) > 1)   result -= e.P_ROOK_PAIR;
    if (GET_PIECE_CNT(pos, PieceColor::BLACK, PieceType::ROOK) > 1)   result += e.P_ROOK_PAIR;

    result += evalPawnStructure(pos);

    for (int color = (int)PieceColor::WHITE; color <= (int)PieceColor::BLACK; color++) {
        
        PieceColor c = static_cast<PieceColor>(color);
        
        uint64_t pawns = GET_PAWNS(pos, (PieceColor)color);

        uint64_t knights = GET_KNIGHTS(pos, (PieceColor)color);
        while (knights) EvalKnight(pos, poplsb(knights), c);
        
        uint64_t bishops = GET_BISHOPS(pos, (PieceColor)color);
        while (bishops) EvalBishop(pos, poplsb(bishops), c);
        
        uint64_t rooks = GET_ROOKS(pos, (PieceColor)color);
        while (rooks) EvalRook(pos, poplsb(rooks), c);
        
        uint64_t queens = GET_QUEENS(pos, (PieceColor)color);
        while (queens) EvalQueen(pos, poplsb(queens), c);

        u_int64_t minor_start_mask = ((PieceColor)color == PieceColor::WHITE) ? MASK_W_MINOR_START : MASK_B_MINOR_START;
        int undeveloped = popcount((knights | bishops) & minor_start_mask);
        v.PositionalThemes[(int)color] -= undeveloped * e.UNDEVELOPED_MINOR;

        int k_sq = GET_KING_SQ(pos, c);
        int k_file = k_sq % 8;
            
        if (k_file >= 2 && k_file <= 5) {
            uint64_t center_files = 0x1818181818181818ULL; 
            if ((pawns & center_files) == 0) {
                v.PositionalThemes[(int)color] -= 40; 
            }
        }

        int center_pawns = popcount(pawns & MASK_CENTER);
        int ext_center_knights = popcount(knights & MASK_EXT_CENTER);
        int ext_center_bishops = popcount(bishops & MASK_EXT_CENTER);
        int ext_center_minors = popcount((knights | bishops) & MASK_EXT_CENTER);

        constexpr u_int64_t NOT_A_FILE = 0xFEFEFEFEFEFEFEFEULL; 
        u_int64_t pawn_phalanx = pawns & ((pawns & NOT_A_FILE) >> 1);
        int center_phalanx = popcount(pawn_phalanx & MASK_CENTER);
        
        uint64_t all_bishop_attacks = 0;
        uint64_t b_copy = bishops; 
        while (b_copy) {
            int sq = __builtin_ctzll(b_copy);
            all_bishop_attacks |= bishop_attacks(sq, pos.all_pieces); 
            b_copy &= b_copy - 1; 
        }
        int bishop_center_pressure = popcount(all_bishop_attacks & MASK_CENTER);
                
        uint64_t all_knight_attacks = 0;
        uint64_t n_copy = knights; 
        while (n_copy) {
            int sq = __builtin_ctzll(n_copy);
            all_knight_attacks |= knight_general_moves[sq]; 
            n_copy &= n_copy - 1;
        }
        int knight_center_pressure = popcount(all_knight_attacks & MASK_CENTER);


        int rooks_on_center_files = popcount(rooks & MASK_CENTER_FILES);

        v.mgMob[(int)color] += (center_pawns * e.MG_CENTER_PAWN) 
                            + (center_phalanx * e.MG_PHALANX_BONUS) 
                            + (ext_center_knights * e.MG_EXT_CENTER_KNIGHT)
                            + (ext_center_bishops * e.MG_EXT_CENTER_BISHOP)
                            + (bishop_center_pressure * e.MG_BISHOP_CENTER_CTRL)
                            + (knight_center_pressure * e.MG_KNIGHT_CENTER_CTRL)
                            + (rooks_on_center_files * e.MG_ROOK_CENTER_FILE);

        v.egMob[(int)color] += (center_pawns * e.EG_CENTER_PAWN)
                            + (rooks_on_center_files * e.EG_ROOK_CENTER_FILE);
    }

    mgScore += (v.mgMob[(int)PieceColor::WHITE] - v.mgMob[(int)PieceColor::BLACK]);
    egScore += (v.egMob[(int)PieceColor::WHITE] - v.egMob[(int)PieceColor::BLACK]);
    if (v.gamePhase > 24) v.gamePhase = 24;
    int mgWeight = v.gamePhase;
    int egWeight = 24 - mgWeight;
    result += ((mgScore * mgWeight) + (egScore * egWeight)) / 24;

    result += (v.Blockages[(int)PieceColor::WHITE] - v.Blockages[(int)PieceColor::BLACK]);
    result += (v.PositionalThemes[(int)PieceColor::WHITE] - v.PositionalThemes[(int)PieceColor::BLACK]);
    result += (v.MaterialAdjustement[(int)PieceColor::WHITE] - v.MaterialAdjustement[(int)PieceColor::BLACK]);

    if (v.attCnt[(int)PieceColor::WHITE] < 2 || GET_PIECE_CNT(pos, PieceColor::WHITE, PieceType::QUEEN) == 0) v.attWeight[(int)PieceColor::WHITE] = 0;
    if (v.attCnt[(int)PieceColor::BLACK] < 2 || GET_PIECE_CNT(pos, PieceColor::BLACK, PieceType::QUEEN) == 0) v.attWeight[(int)PieceColor::BLACK] = 0;
    
    if(v.attWeight[(int)PieceColor::WHITE] > 99) v.attWeight[(int)PieceColor::WHITE] = 99;
    if(v.attWeight[(int)PieceColor::BLACK] > 99) v.attWeight[(int)PieceColor::BLACK] = 99;
    
    result += SafetyTable[v.attWeight[(int)PieceColor::WHITE]];
    result -= SafetyTable[v.attWeight[(int)PieceColor::BLACK]];

    if (result > 0) { stronger = PieceColor::WHITE; weaker = PieceColor::BLACK; }
    else { stronger = PieceColor::BLACK; weaker = PieceColor::WHITE; }

    if (GET_MAT_PAWN(pos, stronger) == 0) {
        if (GET_MAT_PIECE(pos, stronger) < 400) return 0;
        if (GET_MAT_PAWN(pos, weaker) == 0 && (GET_MAT_PIECE(pos, stronger) == 2 * e.PIECE_VALUE[(int)PieceType::KNIGHT])) return 0;
        if (GET_MAT_PIECE(pos, stronger) == e.PIECE_VALUE[(int)PieceType::ROOK] && GET_MAT_PIECE(pos, weaker) == e.PIECE_VALUE[(int)PieceType::BISHOP]) result /= 2;
        if (GET_MAT_PIECE(pos, stronger) == e.PIECE_VALUE[(int)PieceType::ROOK] && GET_MAT_PIECE(pos, weaker) == e.PIECE_VALUE[(int)PieceType::KNIGHT]) result /= 2;
    }

    if (c_stm == PieceColor::BLACK) result = -result;

    return result;
}

void EvalKnight(Position& pos, int sq, PieceColor side) {
    int opp = (int)side ^ 1;
    v.gamePhase += 1;
    
    if (side == PieceColor::WHITE) {
        if (sq == 56 && (IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 48) || IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 50))) v.Blockages[(int)PieceColor::WHITE] -= e.P_KNIGHT_TRAPPED_A8;
        if (sq == 63 && (IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 55) || IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 53))) v.Blockages[(int)PieceColor::WHITE] -= e.P_KNIGHT_TRAPPED_A8;
        if (sq == 48 && IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 40) && IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 49)) v.Blockages[(int)PieceColor::WHITE] -= e.P_KNIGHT_TRAPPED_A7;
        if (sq == 55 && IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 47) && IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 54)) v.Blockages[(int)PieceColor::WHITE] -= e.P_KNIGHT_TRAPPED_A7;
        if (sq == 18 && IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 10) && IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 27) && !IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 28)) v.Blockages[(int)PieceColor::WHITE] -= e.P_C3_KNIGHT;
    } else {
        if (sq == 0 && (IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 8) || IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 10))) v.Blockages[(int)PieceColor::BLACK] -= e.P_KNIGHT_TRAPPED_A8;
        if (sq == 7 && (IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 15) || IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 13))) v.Blockages[(int)PieceColor::BLACK] -= e.P_KNIGHT_TRAPPED_A8;
        if (sq == 8 && IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 16) && IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 9)) v.Blockages[(int)PieceColor::BLACK] -= e.P_KNIGHT_TRAPPED_A7;
        if (sq == 15 && IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 23) && IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 14)) v.Blockages[(int)PieceColor::BLACK] -= e.P_KNIGHT_TRAPPED_A7;
        if (sq == 42 && IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 50) && IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 35) && !IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 36)) v.Blockages[(int)PieceColor::BLACK] -= e.P_C3_KNIGHT;
    }

    int p_cnt = GET_PIECE_CNT(pos, side, PieceType::PAWN);
    if(p_cnt > 8) p_cnt = 8;
    v.MaterialAdjustement[(int)side] += knight_adj[p_cnt];

    uint64_t attacks = knight_general_moves[sq];
    uint64_t safe_moves = attacks & ~GET_OCC_COLOR(pos, side);
    
    int mob = popcount(safe_moves);
    int att = popcount(safe_moves & get_king_zone(GET_KING_SQ(pos, (PieceColor)opp)));

    v.mgMob[(int)side] += 4 * (mob - 4);
    v.egMob[(int)side] += 4 * (mob - 4);

    if (att) {
        v.attCnt[(int)side]++;
        v.attWeight[(int)side] += 2 * att;
    }
}

void EvalBishop(Position& pos, int sq, PieceColor side) {
    int opp = (int)side ^ 1;
    v.gamePhase += 1;

    if (side == PieceColor::WHITE) {
        if (sq == 48 && IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 41)) v.Blockages[(int)PieceColor::WHITE] -= e.P_BISHOP_TRAPPED_A7;
        if (sq == 55 && IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 46)) v.Blockages[(int)PieceColor::WHITE] -= e.P_BISHOP_TRAPPED_A7;
        if (sq == 57 && IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 50)) v.Blockages[(int)PieceColor::WHITE] -= e.P_BISHOP_TRAPPED_A7;
        if (sq == 62 && IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 53)) v.Blockages[(int)PieceColor::WHITE] -= e.P_BISHOP_TRAPPED_A7;
        if (sq == 40 && IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 33)) v.Blockages[(int)PieceColor::WHITE] -= e.P_BISHOP_TRAPPED_A6;
        if (sq == 47 && IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 38)) v.Blockages[(int)PieceColor::WHITE] -= e.P_BISHOP_TRAPPED_A6;
        if (sq == 5  && IS_PIECE(pos, PieceColor::WHITE, PieceType::KING, 6)) v.PositionalThemes[(int)PieceColor::WHITE] += e.RETURNING_BISHOP;
        if (sq == 2  && IS_PIECE(pos, PieceColor::WHITE, PieceType::KING, 1)) v.PositionalThemes[(int)PieceColor::WHITE] += e.RETURNING_BISHOP;
    } else {
        if (sq == 8  && IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 17)) v.Blockages[(int)PieceColor::BLACK] -= e.P_BISHOP_TRAPPED_A7;
        if (sq == 15 && IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 22)) v.Blockages[(int)PieceColor::BLACK] -= e.P_BISHOP_TRAPPED_A7;
        if (sq == 1  && IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 10)) v.Blockages[(int)PieceColor::BLACK] -= e.P_BISHOP_TRAPPED_A7;
        if (sq == 6  && IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 13)) v.Blockages[(int)PieceColor::BLACK] -= e.P_BISHOP_TRAPPED_A7;
        if (sq == 16 && IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 25)) v.Blockages[(int)PieceColor::BLACK] -= e.P_BISHOP_TRAPPED_A6;
        if (sq == 23 && IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 30)) v.Blockages[(int)PieceColor::BLACK] -= e.P_BISHOP_TRAPPED_A6;
        if (sq == 61 && IS_PIECE(pos, PieceColor::BLACK, PieceType::KING, 62)) v.PositionalThemes[(int)PieceColor::BLACK] += e.RETURNING_BISHOP;
        if (sq == 58 && IS_PIECE(pos, PieceColor::BLACK, PieceType::KING, 57)) v.PositionalThemes[(int)PieceColor::BLACK] += e.RETURNING_BISHOP;
    }

    uint64_t attacks = bishop_attacks(sq, GET_OCC_ALL(pos));
    uint64_t safe_moves = attacks & ~GET_OCC_COLOR(pos, side);

    int mob = popcount(safe_moves);
    int att = popcount(safe_moves & get_king_zone(GET_KING_SQ(pos, (PieceColor)opp)));

    v.mgMob[(int)side] += 3 * (mob - 7);
    v.egMob[(int)side] += 3 * (mob - 7);

    if (att) {
        v.attCnt[(int)side]++;
        v.attWeight[(int)side] += 2 * att;
    }
}

void EvalRook(Position& pos, int sq, PieceColor side) {
    int opp = (int)side ^ 1;
    v.gamePhase += 2;

    int p_cnt = GET_PIECE_CNT(pos, side, PieceType::PAWN);
    if(p_cnt > 8) p_cnt = 8;
    v.MaterialAdjustement[(int)side] += rook_adj[p_cnt];

    uint64_t file_mask = get_file_mask(sq);
    bool own_blocking = ((file_mask & GET_PAWNS(pos, side)) != 0);
    bool opp_blocking = ((file_mask & GET_PAWNS(pos, (PieceColor)opp)) != 0);


    if (!own_blocking) {
        if (!opp_blocking) {
            v.mgMob[(int)side] += e.ROOK_OPEN;
            v.egMob[(int)side] += e.ROOK_OPEN;
        } else {
            v.mgMob[(int)side] += e.ROOK_HALF;
            v.egMob[(int)side] += e.ROOK_HALF;
        }
    }

    uint64_t attacks = rook_attacks(sq, GET_OCC_ALL(pos));
    uint64_t safe_moves = attacks & ~GET_OCC_COLOR(pos, side);

    int mob = popcount(safe_moves);
    int att = popcount(safe_moves & get_king_zone(GET_KING_SQ(pos, (PieceColor)opp)));
    
    if (attacks & GET_ROOKS(pos, side)) {
        v.PositionalThemes[(int)side] += e.CONNECTED_ROOKS;
    }
    
    v.mgMob[(int)side] += 2 * (mob - 7);
    v.egMob[(int)side] += 4 * (mob - 7);

    if (att) {
        v.attCnt[(int)side]++;
        v.attWeight[(int)side] += 3 * att;
    }
}

void EvalQueen(Position& pos, int sq, PieceColor side) {
    int opp = (int)side ^ 1;
    v.gamePhase += 4;
    int row = sq / 8;

    if (side == PieceColor::WHITE && row > 1) {
        if (IS_PIECE(pos, PieceColor::WHITE, PieceType::KNIGHT, 1)) v.PositionalThemes[(int)PieceColor::WHITE] -= 2;
        if (IS_PIECE(pos, PieceColor::WHITE, PieceType::BISHOP, 2)) v.PositionalThemes[(int)PieceColor::WHITE] -= 2;
        if (IS_PIECE(pos, PieceColor::WHITE, PieceType::BISHOP, 5)) v.PositionalThemes[(int)PieceColor::WHITE] -= 2;
        if (IS_PIECE(pos, PieceColor::WHITE, PieceType::KNIGHT, 6)) v.PositionalThemes[(int)PieceColor::WHITE] -= 2;
    }

    if (side == PieceColor::BLACK && row < 6) {
        if (IS_PIECE(pos, PieceColor::BLACK, PieceType::KNIGHT, 57)) v.PositionalThemes[(int)PieceColor::BLACK] -= 2;
        if (IS_PIECE(pos, PieceColor::BLACK, PieceType::BISHOP, 58)) v.PositionalThemes[(int)PieceColor::BLACK] -= 2;
        if (IS_PIECE(pos, PieceColor::BLACK, PieceType::BISHOP, 61)) v.PositionalThemes[(int)PieceColor::BLACK] -= 2;
        if (IS_PIECE(pos, PieceColor::BLACK, PieceType::KNIGHT, 62)) v.PositionalThemes[(int)PieceColor::BLACK] -= 2;
    }

    uint64_t attacks = queen_attacks(sq, GET_OCC_ALL(pos));
    uint64_t safe_moves = attacks & ~GET_OCC_COLOR(pos, side);

    int mob = popcount(safe_moves);
    int att = popcount(safe_moves & get_king_zone(GET_KING_SQ(pos, (PieceColor)opp)));

    v.mgMob[(int)side] += 1 * (mob - 14);
    v.egMob[(int)side] += 2 * (mob - 14);

    if (att) {
        v.attCnt[(int)side]++;
        v.attWeight[(int)side] += 4 * att;
    }
}

int wKingShield(Position& pos) {
    int result = 0;
    int k_col = GET_KING_SQ(pos, PieceColor::WHITE) % 8;

    if (k_col > 4) {
        if (IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 13)) result += e.SHIELD_1; else if (IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 21)) result += e.SHIELD_2;
        if (IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 14)) result += e.SHIELD_1; else if (IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 22)) result += e.SHIELD_2;
        if (IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 15)) result += e.SHIELD_1; else if (IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 23)) result += e.SHIELD_2;
    } else if (k_col < 3) {
        if (IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 8))  result += e.SHIELD_1; else if (IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 16)) result += e.SHIELD_2;
        if (IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 9))  result += e.SHIELD_1; else if (IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 17)) result += e.SHIELD_2;
        if (IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 10)) result += e.SHIELD_1; else if (IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 18)) result += e.SHIELD_2;
    }
    return result;
}

int bKingShield(Position& pos) {
    int result = 0;
    int k_col = GET_KING_SQ(pos, PieceColor::BLACK) % 8;

    if (k_col > 4) {
        if (IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 53)) result += e.SHIELD_1; else if (IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 45)) result += e.SHIELD_2;
        if (IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 54)) result += e.SHIELD_1; else if (IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 46)) result += e.SHIELD_2;
        if (IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 55)) result += e.SHIELD_1; else if (IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 47)) result += e.SHIELD_2;
    } else if (k_col < 3) {
        if (IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 48)) result += e.SHIELD_1; else if (IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 40)) result += e.SHIELD_2;
        if (IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 49)) result += e.SHIELD_1; else if (IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 41)) result += e.SHIELD_2;
        if (IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 50)) result += e.SHIELD_1; else if (IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 42)) result += e.SHIELD_2;
    }
    return result;
}

void blockedPieces(Position& pos) {
    if (IS_PIECE(pos, PieceColor::WHITE, PieceType::BISHOP, 2) && IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 11) && !IS_EMPTY(pos, 19)) v.Blockages[(int)PieceColor::WHITE] -= e.P_BLOCK_CENTRAL_PAWN;
    if (IS_PIECE(pos, PieceColor::WHITE, PieceType::BISHOP, 5) && IS_PIECE(pos, PieceColor::WHITE, PieceType::PAWN, 12) && !IS_EMPTY(pos, 20)) v.Blockages[(int)PieceColor::WHITE] -= e.P_BLOCK_CENTRAL_PAWN;
    if (IS_PIECE(pos, PieceColor::BLACK, PieceType::BISHOP, 58) && IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 51) && !IS_EMPTY(pos, 43)) v.Blockages[(int)PieceColor::BLACK] -= e.P_BLOCK_CENTRAL_PAWN;
    if (IS_PIECE(pos, PieceColor::BLACK, PieceType::BISHOP, 61) && IS_PIECE(pos, PieceColor::BLACK, PieceType::PAWN, 52) && !IS_EMPTY(pos, 44)) v.Blockages[(int)PieceColor::BLACK] -= e.P_BLOCK_CENTRAL_PAWN;

    if ((IS_PIECE(pos, PieceColor::WHITE, PieceType::KING, 5) || IS_PIECE(pos, PieceColor::WHITE, PieceType::KING, 6)) && (IS_PIECE(pos, PieceColor::WHITE, PieceType::ROOK, 7) || IS_PIECE(pos, PieceColor::WHITE, PieceType::ROOK, 6))) v.Blockages[(int)PieceColor::WHITE] -= e.P_KING_BLOCKS_ROOK;
    if ((IS_PIECE(pos, PieceColor::WHITE, PieceType::KING, 2) || IS_PIECE(pos, PieceColor::WHITE, PieceType::KING, 1)) && (IS_PIECE(pos, PieceColor::WHITE, PieceType::ROOK, 0) || IS_PIECE(pos, PieceColor::WHITE, PieceType::ROOK, 1))) v.Blockages[(int)PieceColor::WHITE] -= e.P_KING_BLOCKS_ROOK;
    if ((IS_PIECE(pos, PieceColor::BLACK, PieceType::KING, 61) || IS_PIECE(pos, PieceColor::BLACK, PieceType::KING, 62)) && (IS_PIECE(pos, PieceColor::BLACK, PieceType::ROOK, 63) || IS_PIECE(pos, PieceColor::BLACK, PieceType::ROOK, 62))) v.Blockages[(int)PieceColor::BLACK] -= e.P_KING_BLOCKS_ROOK;
    if ((IS_PIECE(pos, PieceColor::BLACK, PieceType::KING, 58) || IS_PIECE(pos, PieceColor::BLACK, PieceType::KING, 57)) && (IS_PIECE(pos, PieceColor::BLACK, PieceType::ROOK, 56) || IS_PIECE(pos, PieceColor::BLACK, PieceType::ROOK, 57))) v.Blockages[(int)PieceColor::BLACK] -= e.P_KING_BLOCKS_ROOK;
}

int evalPawnStructure(Position& pos) {
    int result = 0;
    
    uint64_t w_pawns = GET_PAWNS(pos, PieceColor::WHITE);
    while (w_pawns) result += EvalPawn(pos, poplsb(w_pawns), static_cast<PieceColor>(PieceColor::WHITE));
    
    uint64_t b_pawns = GET_PAWNS(pos, PieceColor::BLACK);
    while (b_pawns) result -= EvalPawn(pos, poplsb(b_pawns), static_cast<PieceColor>(PieceColor::BLACK));

    return result;
}

int EvalPawn(Position& pos, int sq, PieceColor side) {
    int result = 0;
    int flagIsPassed = 1;
    int flagIsWeak = 1;
    int flagIsOpposed = 0;
    
    int opp = (int)side ^ 1;
    uint64_t file_mask = get_file_mask(sq);
    uint64_t adj_mask = get_adjacent_files_mask(sq);

    if (popcount(GET_PAWNS(pos, side) & file_mask) > 1) {
        result -= 20; 
    }

    if ((GET_PAWNS(pos, (PieceColor)opp) & file_mask) != 0) {
        flagIsOpposed = 1;
        flagIsPassed = 0;
    }

    uint64_t forward_span = 0;
    uint64_t backward_span = 0;
    
    if (side == PieceColor::WHITE) {
        forward_span = ~((1ULL << (sq + 1)) - 1) & ~get_file_mask(sq);
        backward_span = ((1ULL << sq) - 1);
    } else {
        forward_span = ((1ULL << sq) - 1);
        backward_span = ~((1ULL << (sq + 1)) - 1) & ~get_file_mask(sq);
    }

    if ((GET_PAWNS(pos, (PieceColor)opp) & (file_mask | adj_mask) & forward_span) != 0) {
        flagIsPassed = 0;
    }

    if ((GET_PAWNS(pos, side) & adj_mask & backward_span) != 0 || 
        (GET_PAWNS(pos, side) & adj_mask & (get_file_mask(sq - (sq%8)))) != 0) { 
        flagIsWeak = 0;
    }

    if (flagIsPassed) {
        if (isPawnSupported(pos, sq, side)) result += e.protected_passer[(int)side][sq];
        else                                result += e.passed_pawn[(int)side][sq];
    }

    if (flagIsWeak) {
        result += e.weak_pawn[(int)side][sq];
        if (!flagIsOpposed) result -= 4;
    }

    return result;
}

int isPawnSupported(Position& pos, int sq, PieceColor side) {
    int opp = (int)side ^ 1;
    uint64_t defenders = pawn_attack_general_moves[opp][sq] & GET_PAWNS(pos, side);
    uint64_t side_by_side = get_adjacent_files_mask(sq) & (0xFFULL << ((sq / 8) * 8));
    defenders |= (GET_PAWNS(pos, side) & side_by_side);

    return defenders != 0 ? 1 : 0;
}