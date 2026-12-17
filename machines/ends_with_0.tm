# ends_with_0.tm : accepts strings that end with 0.
# LOOPS FOREVER on strings that end with 1 and on the empty string.
#
# 0 = scan right to the end, 1 = check the last symbol,
# 2 = accept, 3 and 4 = loop (bounce between two cells forever)
# There is no reject state: this machine never rejects.
states 5
start 0
accept 2

# state read write move next
0 0 0 R 0
0 1 1 R 0
0 _ _ L 1

1 0 0 R 2
1 1 1 R 3
1 _ _ R 3

# Loop: move left, then right, then left, ... without growing the tape.
3 0 0 L 4
3 1 1 L 4
3 _ _ L 4
4 0 0 R 3
4 1 1 R 3
4 _ _ R 3
