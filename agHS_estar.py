#!/usr/bin/env python3
# agHS_estar.py (agent HS): prints the SK-exit tape E* of AGHQ sec. 5 (string building only):
#   $ 1^(4p+7) 1111^q 0 1101 1111^n [0] 1111 R 0 1 $ , R = r digits of b (1111 = 1, 1101 = 0, lowest first).
import sys
p,q,n,b,r=(int(x) for x in (sys.argv[1:6] if len(sys.argv)>5 else (22,7,28,126100715947584950,58)))
R=''.join('1111' if (b>>j)&1 else '1101' for j in range(r))
print('0000'+'1'*(4*p+7)+'1111'*q+'01101'+'1111'*n+'[0]1111'+R+'01'+'0000')
