# nops.py - for bench.ps1: copies a cppparse MASM listing (<name>6.asm) with <count> nop instructions put behind the
# prologue of one function, so that the function's body lies <count> bytes later in the code. The nops run once
# for each call of the function. A kernel of the bench check is timed at several such places, since where a tight
# loop lies changes its time by itself.
#   python nops.py <in.asm> <out.asm> <function> <count>
# <function> is the C++ name of a function at namespace scope (k_sum_index): the PROC whose decorated name begins
# with ?<function>@@ is taken. The nops go behind its .endprolog line, or in front of its first block's label where
# it has no prologue. Exit code 1 with a message where there is no such PROC or no such place.
import re
import sys

if len(sys.argv) != 5:
    sys.exit('usage: python nops.py <in.asm> <out.asm> <function> <count>')
src, dst, fn, count = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
lines = open(src, newline='', encoding='latin-1').read().split('\n')
start = -1
for i, l in enumerate(lines):
    if re.match(r'^\?' + re.escape(fn) + r'@@\S* PROC', l):
        start = i
        break
if start < 0:
    sys.exit('nops.py: no PROC for ' + fn + ' in ' + src)
at = -1
for i in range(start + 1, len(lines)):
    s = lines[i].strip()
    if s.startswith('.endprolog'):
        at = i + 1
        break
    if re.match(r'^\?\S+_B0:', lines[i]):
        at = i
        break
    if s.endswith('ENDP'):
        break
if at < 0:
    sys.exit('nops.py: no place behind the prologue of ' + fn + ' in ' + src)
eol = '\r' if lines[at - 1].endswith('\r') else ''
lines[at:at] = ['        nop' + eol] * count
open(dst, 'w', newline='', encoding='latin-1').write('\n'.join(lines))
