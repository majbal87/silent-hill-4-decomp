"""The alignment study: judge every structure with a vector field alone. Reads lines file:name (tools/xbox/align_trial.py structs) from the
standard input; for each it builds the base and the base with this structure's vector fields aligned, both on the files that name the
structure or one that holds it by value, and prints what the structure wins and loses and the count of clashing addresses before and after.
Usage, from the project's folder: python3 -I tools/xbox/align_each.py <tag for the trial names> <runs at once> <base selectors of align_trial.py ...> < list
docs/xbox/alignment.md has what came out (work/xbox/align/each.tsv)."""
import sys,re,os,subprocess,pathlib,collections,concurrent.futures as cf
R=pathlib.Path('.').resolve(); BASE=R/'work/xbox/align-base'; OUT=R/'work/xbox/align'
tag=sys.argv[1]; jobs=int(sys.argv[2]); base=sys.argv[3:]
def defs(t):
    blank=re.sub(r'/\*.*?\*/|//[^\n]*',lambda m:re.sub(r'[^\n]',' ',m[0]),t,flags=re.S); out=[]; 
    for m in re.finditer(r'\b(?:struct|union)\b[^;{}()=]*\{',blank):
        d=1;i=m.end()
        while d and i<len(blank): d+=(blank[i]=='{')-(blank[i]=='}'); i+=1
        tail=blank[i:i+120].split(';')[0]; head=re.sub(r'\b(typedef|struct|union)\b|\{|__declspec\(align\(16\)\)','',blank[m.start():m.end()]).strip()
        names={n.strip().split('[')[0] for n in tail.split(',') if n.strip() and '*' not in n}|({head} if head else set())
        out.append((names,blank[m.end():i]))
    return out
files=[f for f in sorted(BASE.rglob('*')) if f.suffix.lower() in('.c','.cpp','.h','.inc')]
text={str(f.relative_to(BASE)):f.read_text(errors='surrogateescape') for f in files}
D=[d for f,t in text.items() for d in defs(t)]
def holders(name):
    seen={name}; todo=[name]
    while todo:
        n=todo.pop()
        for names,body in D:
            if re.search(r'(?<![\w*])%s\s+\w+\s*(\[[^\]]*\]\s*)*[;,]'%re.escape(n),body) and not names<=seen:
                for x in names:
                    if x not in seen: seen.add(x); todo.append(x)
    return seen
def cfiles(names):
    pat=re.compile(r'\b(?:%s)\b'%'|'.join(map(re.escape,sorted(names))))
    hs={f for f,t in text.items() if f.endswith('.h') and pat.search(t)}
    # headers that use the names in macros or inline functions carry them into every file that includes them; keep it simple: files that name them, or include such a header directly
    inc=re.compile(r'#include\s+"(?:%s)"'%'|'.join(re.escape(pathlib.Path(h).name) for h in hs)) if hs else None
    return sorted(f for f,t in text.items() if f.endswith(('.c','.cpp')) and (pat.search(t)))
def run(name,sel,flist):
    lf=OUT/f'{name}.list'; lf.write_text('\n'.join(flist)+'\n')
    subprocess.run([sys.executable,'-I','tools/xbox/align_trial.py','run',name,*sel],capture_output=True,text=True,env={**os.environ,'ALIGN_FILES':str(lf)})
    res={}; L=[l for l in (OUT/f'{name}.log').read_text().split('\n') if l.startswith(('MATCH','DIFFERENT'))]
    return collections.Counter((l.split()[1],l.split()[2]) for l in L if l.startswith('MATCH')), sum('here but at' in l for l in L)
def one(k_s):
    k,s=k_s; f,name=s.rsplit(':',1); names=holders(name); fl=cfiles(names)
    if not fl: return s,0,0,0,0,0,''
    a,ca=run(f'{tag}_{k}_a',base,fl); b,cb=run(f'{tag}_{k}_b',base+['members:^'+re.escape(s)+'$'],fl)
    win=sorted((b-a).elements()); lose=sorted((a-b).elements())
    for n in (f'{tag}_{k}_a',f'{tag}_{k}_b'):
        import shutil; shutil.rmtree(R/f'work/xbox/align-trial-{n}',ignore_errors=True)
    return s,len(fl),len(win),len(lose),ca,cb,' '.join(x[1] for x in win[:4])+' | '+' '.join(x[1] for x in lose[:4])
S=[l.strip() for l in sys.stdin if l.strip()]
with cf.ThreadPoolExecutor(jobs) as ex:
    for s,nf,w,l,ca,cb,ex_ in ex.map(one,enumerate(S)):
        print(f'{s}\t{nf} files\twins {w}\tloses {l}\tclashes {ca}->{cb}\t{ex_}',flush=True)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
