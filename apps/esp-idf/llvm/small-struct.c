struct s { unsigned char a, b; }; struct s give(int x) { struct s r = { x, x >> 8 }; return r; }
