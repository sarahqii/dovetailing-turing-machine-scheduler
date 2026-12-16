# zeros_then_ones.tm : accepts 0^n 1^n for n >= 0 (e.g. "", 01, 0011).
# Always halts (a decider). This language is not regular,
# so no DFA recognizes it, but a TM can.
#
# Idea: erase the first 0 and the last 1, then repeat on what is left.
# 0 = at the left end of what is left
# 1 = move right to the end
# 2 = at the last symbol: it must be 1
# 3 = move left back to the start
# 4 = accept, 5 = reject
states 6
start 0
accept 4
reject 5

# state read write move next
0 _ _ R 4
0 0 _ R 1
0 1 1 R 5

1 0 0 R 1
1 1 1 R 1
1 _ _ L 2

2 1 _ L 3
2 0 0 R 5
2 _ _ R 5

3 0 0 L 3
3 1 1 L 3
3 _ _ R 0
