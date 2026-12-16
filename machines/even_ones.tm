# even_ones.tm : accepts strings with an even number of 1s.
# Always halts (a decider).
#
# 0 = even so far, 1 = odd so far, 2 = accept, 3 = reject
states 4
start 0
accept 2
reject 3

# state read write move next
0 0 0 R 0
0 1 1 R 1
0 _ _ R 2
1 0 0 R 1
1 1 1 R 0
1 _ _ R 3
