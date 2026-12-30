"""Random structured programs: End SetErr / ErrFail. Runtime with records (rule 'new' or 'old') against scope instances."""
import random, sys, time
class Jump(Exception):
    def __init__(s,tok): s.tok=tok
class Leave(Exception): pass
class Ret(Exception): pass
class Stop(Exception): pass
class Loop(Exception): pass
# statements: ('err',n,count) ('call',k) ('block',list) ('seterr',id,body,how) ('clr',) ('fail',)
def gen(r,depth,nsub,inh=False,idc=None):
    out=[]
    for _ in range(r.randint(1,4)):
        x=r.random()
        if x<.24: out.append(('err',idc.n('e'),r.choice([1,1,2,3])))
        elif x<.42: out.append(('call',r.randrange(nsub)))
        elif x<.60 and depth<3: out.append(('block',gen(r,depth+1,nsub,inh,idc)))
        elif x<.86 and not inh: out.append(('seterr',idc.n('h'),gen(r,depth+1,nsub,True,idc) if r.random()<.8 else [],r.choice(['fall','fall','leave','retry','fail'])))
        elif x<.92: out.append(('clr',))
        elif x<.96: out.append(('fail',))
        else: out.append(('nop',))
    return out
class Ids:
    def __init__(s): s.c={}
    def n(s,k): s.c[k]=s.c.get(k,0)+1; return k+str(s.c[k])
class Base:
    def __init__(s,main,subs,limit=400): s.subs=subs; s.main=main; s.tr=[]; s.fired={}; s.steps=0; s.limit=limit; s.lastmsg=None
    def step(s):
        s.steps+=1
        if s.steps>s.limit: raise Loop()
    def run(s):
        try: s.body(s.main,0,0,None); s.tr.append('end')
        except Stop: s.tr.append('report')
        except Loop: s.tr.append('LOOP')
        except (Leave,Ret): s.tr.append('end')
        return s.tr
    def body(s,st,level,d,inh):
        i=0; pc={}
        while i<len(st):
            t=st[i]; i+=1; s.step()
            try: s.one(t,level,d,inh,pc,i)
            except Jump as j:
                while True:
                    if not s.mine(j,pc): raise j
                    h,ret=pc[s.key(j)]; s.tr.append((h[1],s.msg(j)))
                    try:
                        s.body(h[2],level,d if inh is None else d,(h,level,d)) if h[2] else None
                        if h[3] in('fall','fail'): s.passon(h,level,d)
                        if h[3]=='leave': raise Leave()
                        i=ret; break
                    except Jump as j2: j=j2
    def one(s,t,level,d,inh,pc,i):
        k=t[0]
        if k=='err':
            f=s.fired.get(t[1],0)
            if f<t[2]: s.fired[t[1]]=f+1; s.err(t[1],level)
        elif k=='call':
            if level>5: return
            s.enter(level+1)
            try: s.body(s.subs[t[1]],level+1,0,None)
            except (Leave,Ret): pass
            s.leavecall(level+1)
        elif k=='block':
            s.eb(level,d+1)
            try: s.body(t[1],level,d+1,inh)
            except Leave: pass
            s.endblock(level,d+1)
        elif k=='seterr': pc[t[1]]=(t,i); s.install(t,level,d,pc)
        elif k=='clr': s.clr(level,d if inh is None else d)
        elif k=='fail':
            if inh and inh[1]==level: s.passon(inh[0],level,inh[2])
            else: s.failout(level)
    def enter(s,l): pass
    def eb(s,l,d): pass
class Rt(Base):
    """records: [addr,level,depth,msg,token]"""
    def __init__(s,*a,rule='new',**k): super().__init__(*a,**k); s.r=[]; s.rule=rule; s.last=None; s.n=0
    def own(s,l,d):
        while s.r and s.r[-1][1]==l and s.r[-1][2]>=d: s.r.pop()
    def install(s,t,l,d,pc): s.own(l,d); s.n+=1; s.r.append([t[1],l,d,None,(t[1],id(pc))])
    def endblock(s,l,d): s.own(l,d)
    def clr(s,l,d): s.own(l,d)
    def leavecall(s,l):
        while s.r and s.r[-1][1]>=l: s.r.pop()
    def err(s,m,l):
        s.lastmsg=m; s.raise_(m,l)
    def raise_(s,m,l):
        while s.r and s.r[-1][1]>l: s.r.pop()
        if not s.r: raise Stop()
        s.r[-1][3]=m; s.last=s.r[-1]; s.lastmsg=m; j=Jump(s.r[-1][4]); j.m=m; raise j
    def passon(s,h,l,d):
        if s.rule=='new':
            for i in range(len(s.r)-1,-1,-1):
                if s.r[i][0]==h[1]:
                    if s.r[i][3] is not None: m=s.r[i][3]; del s.r[i:]; return s.raise_(m,l)
                    break
            m=s.lastmsg
        else:
            m=s.lastmsg
            for x in s.r:
                if x[1]==l and x[0]==h[1]: m=x[3]
            s.own(l,d)
        if m is not None: s.raise_(m,l)
    def failout(s,l):
        if s.rule in('new','mix'):
            for i in range(len(s.r)-1,-1,-1):
                if s.r[i][3] is not None: m=s.r[i][3]; del s.r[i:]; return s.raise_(m,l)
        else:
            for i in range(len(s.r)):
                if s.r[i] is s.last: del s.r[i:]; break
        if s.lastmsg is not None: s.raise_(s.lastmsg,l)
    def key(s,j): return j.tok[0]
    def mine(s,j,pc): return j.tok[1]==id(pc)
    def msg(s,j): return j.m
class Ref(Base):
    """scope instances: each open block/call holds at most one handler; a passed-on error goes to the next scope outwards"""
    def __init__(s,*a,**k): super().__init__(*a,**k); s.sc=[[0,0,None]]
    def enter(s,l): s.sc.append([l,0,None])
    def eb(s,l,d): s.trim(l,d); s.sc.append([l,d,None])
    def trim(s,l,d):
        while s.sc and (s.sc[-1][0],s.sc[-1][1])>=(l,d) : s.sc.pop()
    def cut(s,l,d):
        while (s.sc[-1][0],s.sc[-1][1])>(l,d): s.sc.pop()
        return s.sc[-1]
    def install(s,t,l,d,pc): s.cut(l,d)[2]=[t[1],None,(t[1],id(pc))]
    def endblock(s,l,d): s.trim(l,d)
    def leavecall(s,l): s.trim(l,0)
    def clr(s,l,d): s.cut(l,d)[2]=None
    def err(s,m,l): s.lastmsg=m; s.up(len(s.sc)-1,m)
    def up(s,i,m):
        while i>=0:
            h=s.sc[i][2]
            if h: del s.sc[i+1:]; h[1]=m; s.lastmsg=m; j=Jump(h[2]); j.m=m; raise j
            i-=1
        raise Stop()
    def passon(s,h,l,d):
        i=max(k for k,x in enumerate(s.sc) if (x[0],x[1])<=(l,d)); x=s.sc[i][2]
        m=s.lastmsg if not x or x[0]!=h[1] else x[1]
        if x: s.sc[i][2]=None
        if m is not None: s.up(i,m)
    def failout(s,l):
        for i in range(len(s.sc)-1,-1,-1):
            h=s.sc[i][2]
            if h and h[1] is not None: s.sc[i][2]=None; return s.up(i-1,h[1])
        if s.lastmsg is not None: s.up(len(s.sc)-1,s.lastmsg)
    key=Rt.key; mine=Rt.mine; msg=Rt.msg
def main():
    sys.setrecursionlimit(9000); t0=time.time(); n=0; stat={}; ex={}
    seed=int(sys.argv[1]); 
    while time.time()-t0<float(sys.argv[2]):
        r=random.Random(seed*10**7+n); n+=1; ids=Ids(); ns=r.randint(1,3)
        subs=[gen(r,0,ns,False,ids) for _ in range(ns)]; mainp=gen(r,0,ns,False,ids)+gen(r,0,ns,False,ids)
        ref=Ref(mainp,subs).run()
        if any(isinstance(x,tuple) for x in ref): stat['with handler']=stat.get('with handler',0)+1
        if ref[-1]=='LOOP': stat['ref loop']=stat.get('ref loop',0)+1
        for rule in('new','mix'):
            x=Rt(mainp,subs,rule=rule).run()
            if x[-1]=='LOOP' and ref[-1]!='LOOP': stat[rule+' endless']=stat.get(rule+' endless',0)+1
            if x!=ref and ref[-1]!='LOOP':
                stat[rule+' differs']=stat.get(rule+' differs',0)+1
                size=len(str((mainp,subs)))
                if rule not in ex or size<ex[rule][0]: ex[rule]=(size,mainp,subs,ref[:12],x[:12])
    print(seed,n,stat); 
    if seed==1:
        for k,v in ex.items(): print(k,v)
main()
