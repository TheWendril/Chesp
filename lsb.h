inline int pop_lsb(uint64_t& bb) {
    int sq = __builtin_ctzll(bb); 
    bb &= bb - 1;                 
    return sq;
}