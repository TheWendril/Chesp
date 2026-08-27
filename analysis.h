#include "openings.h"
#include "draw.h"
#include <future>
#include <vector>
#include <atomic>
#include <algorithm>

// A função negamax continua EXATAMENTE igual.
// Apenas certifique-se de que eval(), generate_moves(), e make_move()
// não utilizem variáveis globais mutáveis (devem ser thread-safe).
int negamax(Position& pos, int depth, int alpha, int beta, PieceColor stm) { 

    uint64_t hash = get_board_hash(pos);

    if (depth == 0) {
        return eval(pos, stm);
    }

    auto moves = generate_moves(pos, stm);
    
    if (moves.size() == 0) {
        if (is_king_in_check(pos, stm)) {
            return -100000 + (100 - depth); 
        } else {
            return 0; 
        }
    }

    PieceColor opp = (PieceColor)((int)stm ^ 1);
    
    int best_score = -1000000; 

    for (Move move : moves) {
        Position next = pos;
        make_move(move, next, stm);

        auto child = negamax(next, depth - 1, -beta, -alpha, opp);
        int score = -child;

        if (score > best_score) {
            best_score = score;
        }

        if (score > alpha)
            alpha = score;

        if (alpha >= beta)
            break;
    }

    return best_score;
}

Move find_best_move(Position& pos, PieceColor pc, int depth) {

    Move book_move;
    if (get_book_move(pos, book_move)) {
        return book_move; 
    }

    auto moves = generate_moves(pos, pc);

    if (moves.size() == 0)
        return {255, 255};

    PieceColor opp = (PieceColor)((int)pc ^ 1);
    int beta = 1000000;

    // Alpha compartilhado entre todas as threads para manter o pruning eficiente
    std::atomic<int> shared_alpha(-1000000);
    
    // Vetor para armazenar as "promessas" de resultado de cada thread
    std::vector<std::future<std::pair<Move, int>>> futures;

    for (Move move : moves) {
        // Lança uma thread para cada movimento possível na raiz
        futures.push_back(std::async(std::launch::async, [move, pos, pc, opp, depth, &shared_alpha, beta]() {
            Position next = pos;
            make_move(move, next, pc);
            
            // Lê o melhor alpha encontrado até o momento por qualquer thread
            int current_alpha = shared_alpha.load();
            
            int score = -negamax(next, depth - 1, -beta, -current_alpha, opp);

            // Atualiza o shared_alpha de forma segura (thread-safe) se encontrarmos um score melhor
            int a = shared_alpha.load();
            while (score > a && !shared_alpha.compare_exchange_weak(a, score)) {
                // O loop garante que atualizaremos o alpha a não ser que 
                // outra thread já tenha colocado um valor ainda maior.
            }

            return std::make_pair(move, score);
        }));
    }

    Move best_move = moves.front();
    int best_score = -1000000;

    // Coleta os resultados de todas as threads assim que terminarem
    for (auto& f : futures) {
        auto result = f.get(); // Bloqueia até a thread terminar
        
        if (result.second > best_score) {
            best_score = result.second;
            best_move = result.first;
        }
    }

    return best_move;
}