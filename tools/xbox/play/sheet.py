"""Joins pictures of a run (tools/xbox/play/run.sh) into one, to look at them at once.
Usage: python3 tools/xbox/play/sheet.py <out.png> <pictures in a row> <step> <picture.png ...>      step 3: every third point of every third line, so a third of the size
rd(file) -> width, height, points and wr(file, width, height, points): a small reader and writer of PNG files; cmp.py uses them too.
Exit status: 0 written. 2 wrong use."""
import sys,struct,zlib,pathlib,subprocess
def rd(p):
    b=open(p,'rb').read(); i=8; idat=b''; 
    while i<len(b):
        n=struct.unpack('>I',b[i:i+4])[0]; t=b[i+4:i+8]; d=b[i+8:i+8+n]
        if t==b'IHDR': w,h,bd,ct=struct.unpack('>IIBB',d[:10])
        if t==b'IDAT': idat+=d
        i+=12+n
    ch={2:3,6:4,0:1}[ct]; r=zlib.decompress(idat); st=w*ch; out=bytearray(); prev=bytearray(st); o=0
    for y in range(h):
        f=r[o]; line=bytearray(r[o+1:o+1+st]); o+=1+st
        for x in range(st):
            a=line[x-ch] if x>=ch else 0; u=prev[x]; c=prev[x-ch] if x>=ch else 0
            if f==1: line[x]=(line[x]+a)&255
            elif f==2: line[x]=(line[x]+u)&255
            elif f==3: line[x]=(line[x]+(a+u)//2)&255
            elif f==4:
                pp=a+u-c; pa,pb,pc=abs(pp-a),abs(pp-u),abs(pp-c); line[x]=(line[x]+(a if pa<=pb and pa<=pc else u if pb<=pc else c))&255
        out+=line; prev=line
    if ch==4: out=bytes(v for i,v in enumerate(out) if i%4!=3)
    if ch==1: out=bytes(v for v in out for _ in range(3))
    return w,h,bytes(out)
def wr(p,w,h,d):
    raw=b''.join(b'\0'+d[y*w*3:(y+1)*w*3] for y in range(h)); c=lambda t,x: struct.pack('>I',len(x))+t+x+struct.pack('>I',zlib.crc32(t+x))
    open(p,'wb').write(b'\x89PNG\r\n\x1a\n'+c(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+c(b'IDAT',zlib.compress(raw,6))+c(b'IEND',b''))
out,cols,step=(sys.argv[1:4]+['']*3)[:3]; fs=sys.argv[4:]; T=[]
if not (cols.isdigit() and step.isdigit() and int(cols) and int(step) and fs and all(pathlib.Path(f).is_file() for f in fs)): print(__doc__,file=sys.stderr); sys.exit(2)
cols,step=int(cols),int(step)
for f in fs:
    w,h,d=rd(f); W,H=w//step,h//step; T.append((W,H,b''.join(d[(y*step*w+x*step)*3:(y*step*w+x*step)*3+3] for y in range(H) for x in range(W))))
W,H,_=T[0]; rows=(len(T)+cols-1)//cols; S=bytearray(W*cols*H*rows*3)
for k,(w,h,d) in enumerate(T):
    X,Y=k%cols*W,k//cols*H
    for y in range(min(h,H)): q=((Y+y)*W*cols+X)*3; S[q:q+min(w,W)*3]=d[y*w*3:y*w*3+min(w,W)*3]
wr(out,W*cols,H*rows,bytes(S))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
