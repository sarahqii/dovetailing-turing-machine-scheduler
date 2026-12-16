# starts_with_1.tm : accepts strings that start with 1.
# LOOPS FOREVER on strings that start with 0 and on the empty string.
# This is the machine that makes FIFO get stuck.
#
# 0 = start, 1 = accept, 2 and 3 = loop (bounce between two cells forever)
# There is no reject state: this machine never rejects.
states 4
start 0
accept 1

# state read write move next
0 1 1 R 1
0 0 0 R 2
0 _ _ R 2

# Loop: move left, then right, then left, ... without growing the tape.
2 0 0 L 3
2 1 1 L 3
2 _ _ L 3
3 0 0 R 2
3 1 1 R 2
3 _ _ R 2
