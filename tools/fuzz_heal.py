import sys, os, importlib.util
sys.path.insert(0, os.path.join(os.environ["ROOT"], "tools"))
spec=importlib.util.spec_from_file_location("heal", os.path.join(os.environ["ROOT"],"tools/oracle_heal_check.py"))
h=importlib.util.module_from_spec(spec); spec.loader.exec_module(h)
st=0xf00d
def rnd(lo,hi):
    global st; st=(st*1103515245+12345)&0xFFFFFFFF; return lo+st%(hi-lo+1)
m=mm=0; ex=[]
for _ in range(200):
    mag=rnd(1,40); mx=rnd(20,200); hp=rnd(1,mx)
    try: gh,_=h.run(1234,mag,1,hp,mx)   # family 1 = heal
    except Exception: continue
    wh=h.predict_heal(mag,hp,mx)
    if gh==(wh&0xFFFF): m+=1
    else:
        mm+=1
        if len(ex)<6: ex.append((mag,hp,mx,gh,wh))
print(f"heal 0x21F41 fuzz: {m} match, {mm} mismatch")
if ex: print("mismatches (m,hp,max,orig,port):",ex)
