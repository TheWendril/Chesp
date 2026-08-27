#define COLOR_WHITE "\033[97m"      
#define COLOR_DARK_GRAY "\033[90m"  
#define COLOR_RESET "\033[0m"

enum class PieceColor { WHITE, BLACK };
enum class PieceType { KING, QUEEN, ROOK, BISHOP, KNIGHT, PAWN, NONE};
enum class GameResult { WHITE, BLACK, DRAW };

struct Position {
    u_int64_t white_pawn;
    u_int64_t white_king;
    u_int64_t white_queen;
    u_int64_t white_rook;
    u_int64_t white_bishop;
    u_int64_t white_knight;
    u_int64_t white_all;

    u_int64_t black_pawn;
    u_int64_t black_king;
    u_int64_t black_queen;
    u_int64_t black_rook;
    u_int64_t black_bishop;
    u_int64_t black_knight;
    u_int64_t black_all;

    u_int64_t all_pieces;
    
    uint8_t castlingRights = 15;
};


char get_piece(const Position &p, int sq) {
    u_int64_t mask = 1ULL << sq;

    if (p.white_pawn   & mask) return 'P';
    if (p.white_rook   & mask) return 'R';
    if (p.white_knight & mask) return 'N';
    if (p.white_bishop & mask) return 'B';
    if (p.white_queen  & mask) return 'Q';
    if (p.white_king   & mask) return 'K';

    if (p.black_pawn   & mask) return 'p';
    if (p.black_rook   & mask) return 'r';
    if (p.black_knight & mask) return 'n';
    if (p.black_bishop & mask) return 'b';
    if (p.black_queen  & mask) return 'q';
    if (p.black_king   & mask) return 'k';

    return '.';
}




void print_board(const Position& position) {

    for (int rank = 7; rank >= 0; rank--) {
        std::cout << rank + 1 << " | "; 
        
        for (int file = 0; file < 8; file++) {
            
            int square = rank * 8 + file;
            u_int64_t mask = 1ULL << square;
            
            if      (position.white_pawn   & mask) std::cout << COLOR_WHITE << "♟ " << COLOR_RESET;
            else if (position.white_knight & mask) std::cout << COLOR_WHITE << "♞ " << COLOR_RESET;
            else if (position.white_bishop & mask) std::cout << COLOR_WHITE << "♝ " << COLOR_RESET;
            else if (position.white_rook   & mask) std::cout << COLOR_WHITE << "♜ " << COLOR_RESET;
            else if (position.white_queen  & mask) std::cout << COLOR_WHITE << "♕ " << COLOR_RESET;
            else if (position.white_king   & mask) std::cout << COLOR_WHITE << "♚ " << COLOR_RESET;
            
            else if (position.black_pawn   & mask) std::cout << COLOR_DARK_GRAY << "♟ " << COLOR_RESET;
            else if (position.black_knight & mask) std::cout << COLOR_DARK_GRAY << "♞ " << COLOR_RESET;
            else if (position.black_bishop & mask) std::cout << COLOR_DARK_GRAY << "♝ " << COLOR_RESET;
            else if (position.black_rook   & mask) std::cout << COLOR_DARK_GRAY << "♜ " << COLOR_RESET;
            else if (position.black_queen  & mask) std::cout << COLOR_DARK_GRAY << "♕ " << COLOR_RESET;
            else if (position.black_king   & mask) std::cout << COLOR_DARK_GRAY << "♚ " << COLOR_RESET;
            
            else {
                std::cout << COLOR_RESET << ". ";
            }
        }
        std::cout << std::endl; 
    }
    
    std::cout << "  -----------------" << std::endl;
    std::cout << "    A B C D E F G H" << std::endl;
}