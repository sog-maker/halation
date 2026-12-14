# SPDX-License-Identifier: MPL-2.0
import sys
def leb(b, i):
    r = s = 0
    while True:
        c = b[i]; i += 1; r |= (c & 127) << s; s += 7
        if c < 128:
            return r, i
b = open(sys.argv[1], 'rb').read()
out, i = bytearray(b[:8]), 8
while i < len(b):
    n, j = leb(b, i + 1)
    l, k = leb(b, j)
    if not (b[i] == 0 and b[k:k + l].startswith(b'.debug')):
        out += b[i:j + n]
    i = j + n
assert b'/home/' not in out and b'/tmp/' not in out, 'a local path is left in the wasm'
open(sys.argv[1], 'wb').write(out)
