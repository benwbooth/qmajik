import sys, os
sys.path.insert(0, os.path.join(os.environ["ROOT"], "tools"))
import importlib.util
spec=importlib.util.spec_from_file_location("bolt", os.path.join(os.environ["ROOT"],"tools/oracle_bolt_check.py"))
bolt=importlib.util.module_from_spec(spec); spec.loader.exec_module(bolt)
st=0xbeef
def rnd(lo,hi):
    global st; st=(st*1103515245+12345)&0xFFFFFFFF; return lo+st%(hi-lo+1)
m=mm=0; ex=[]
for _ in range(200):
    seed=rnd(1,0xffff); mag=rnd(1,60); hp=rnd(200,600)
    try: gh,gs=bolt.run(seed,mag,hp)
    except Exception: continue
    wh,ws=bolt.predict(seed,mag,hp,0)
    if gh==(wh&0xFFFF) and gs==ws: m+=1
    else:
        mm+=1
        if len(ex)<6: ex.append((seed,mag,hp,gh,wh&0xFFFF))
print(f"cb35 bolt impact 0x2F61C fuzz: {m} match, {mm} mismatch")
if ex: print("mismatches (seed,m,hp,orig_hp,port_hp):",ex)
