"""Read an Xbox disc image (XDVDFS).
  list      every file with its size and place      hash   SHA-256, size and name of every file      extract   writes all files into OUTDIR
Usage: python3 -I tools/xbox/xdvdfs.py list|hash IMAGE      python3 -I tools/xbox/xdvdfs.py extract IMAGE OUTDIR
An image that is cut off is told so ("short read"): the file at which it ends is not left half written, those before it stay.
Exit status: 0 done. 1 the image is no Xbox disc, or it is cut off. 2 wrong use, a file or folder that cannot be read or written, or an image whose lists of files are broken
(a folder that contains itself, a list that leads back to itself or out of its room, a name that is no file name)."""
import sys,struct,os,hashlib
def short(path,left,sz): return SystemExit("short read: the image ends inside %s (%d of its %d bytes are missing), so it is not whole"%(path,left,sz))
def odd(s): print(s,file=sys.stderr); sys.exit(2)
MAGIC=b"MICROSOFT*XBOX*MEDIA"
def find_base(f,sz):
    for base in (0,0x18300000,0x0FD90000,0x02080000):
        if base+0x10800<=sz:
            f.seek(base+0x10000)
            if f.read(20)==MAGIC: return base
    raise SystemExit("no XDVDFS")
def walk(f,base,sector,size):
    """every entry as (path, sector, size, kind); a folder's path ends with /"""
    out=[]; todo=[("",sector,size,())]                  # up: the folders that this one lies in, by their sectors
    while todo:
        prefix,sector,size,up=todo.pop(); where=prefix or "its root"
        if sector in up: odd("broken image: the folder %s contains itself"%where)
        f.seek(base+sector*2048); tab=f.read((size+2047)//2048*2048)
        if len(tab)<size: raise SystemExit("short read: the image ends before the list of files in %s, so it is not whole"%where)
        nodes=[0]; seen=set()
        while nodes:
            o=nodes.pop()*4
            if o>=len(tab) or tab[o:o+2]==b"\xff\xff": continue
            if o in seen: odd("broken image: the list of files in %s leads back to itself"%where)
            seen.add(o)
            if o+14>len(tab) or o+14+tab[o+13]>len(tab): odd("broken image: the list of files in %s leads out of its room"%where)
            l,r,sec,sz,attr,nl=struct.unpack_from("<HHIIBB",tab,o); path=prefix+tab[o+14:o+14+nl].decode("latin-1"); nodes+=[n for n in (l,r) if n]
            if attr&0x10:
                out.append((path+"/",sec,0,attr))
                if sz: todo.append((path+"/",sec,sz,up+(sector,)))
            else: out.append((path,sec,sz,attr))
    return out
def entries(p):
    sz=os.path.getsize(p); f=open(p,"rb"); base=find_base(f,sz)
    f.seek(base+0x10000+20); rs,rsz=struct.unpack("<II",f.read(8))
    out=walk(f,base,rs,rsz); out.sort(key=lambda e:e[0].lower())
    return f,base,out
def main():
    A=sys.argv[1:]
    if A and A[0] in ("-h","--help"): print(__doc__); return
    if len(A)<2 or A[0] not in ("list","hash","extract") or len(A)!=2+(A[0]=="extract"): print(__doc__,file=sys.stderr); sys.exit(2)
    cmd,p=A[:2]
    if not os.path.isfile(p): print("%s: there is no such file"%p,file=sys.stderr); sys.exit(2)
    f,base,out=entries(p)
    if cmd=="list":
        for path,sec,sz,attr in out: print("%12d %8d %s"%(sz,sec,path))
        print("# base 0x%X, %d files, %d bytes"%(base,sum(1 for e in out if not e[0].endswith("/")),sum(e[2] for e in out)))
    elif cmd=="hash":
        for path,sec,sz,attr in out:
            if path.endswith("/"): continue
            h=hashlib.sha256(); f.seek(base+sec*2048); left=sz
            while left:
                b=f.read(min(left,1<<22));
                if not b: raise short(path,left,sz)
                h.update(b); left-=len(b)
            print(h.hexdigest(),sz,path)
    elif cmd=="extract":
        od=A[2]
        if os.path.exists(od) and not os.path.isdir(od): odd("%s: is no folder, so nothing can be written into it"%od)
        for path,sec,sz,attr in out:
            if ".." in path.split("/") or path.startswith("/") or "\0" in path: odd("broken image: %r is no name for a file"%path)
            t=os.path.join(od,path)
            if path.endswith("/"): os.makedirs(t,exist_ok=True); continue
            os.makedirs(os.path.dirname(t) or ".",exist_ok=True)
            f.seek(base+sec*2048); left=sz
            with open(t,"wb") as o:
                while left:
                    b=f.read(min(left,1<<22))
                    if not b: break
                    o.write(b); left-=len(b)
            if left: os.remove(t); raise short(path,left,sz)
        print("extracted",len(out))
try: main()
except OSError as e: odd("%s: cannot be read or written (%s)"%(e.filename or "the image or the folder",e.strerror))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
