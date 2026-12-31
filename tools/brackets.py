"""brackets.py file.c func: puts brackets around the right side of each plain assignment of the function, one at a time (it can change the code)"""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys,re; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parent)); from try_versions import *
p,F=sys.argv[1:3]; s=open(R+p).read()
m=[x for x in re.finditer(r'// PC [^\n]*\n[^\n(]*?\b(\w+)\s*\(',s) if x[1]==F][0]
f=s[m.start():s.index('\n}\n',m.start())]
V={'none':[]}
for l in f.split('\n'):
    q=re.match(r'^( +(?:if \(.*?\) |else )?)([\w\[\]>.\- ]+?) ([-+*]?=) (.+);(.*)$',l)
    if q and '=' not in q[4] and not l.strip().startswith(('static','for')): V[l.strip()[:60]]=[(l,f'{q[1]}{q[2]} {q[3]} ({q[4]});{q[5]}')]
r=mv(p,F,V,True); base=r[0][1]
for n,l in r:
    if l!=base or n=='none': print(n,'|',l[:90])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
