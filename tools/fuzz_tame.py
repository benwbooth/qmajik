import sys, os, importlib.util
sys.path.insert(0, os.path.join(os.environ["ROOT"], "tools"))
spec=importlib.util.spec_from_file_location("tm", os.path.join(os.environ["ROOT"],"tools/oracle_tame_check.py"))
tm=importlib.util.module_from_spec(spec)
try: spec.loader.exec_module(tm)
except SystemExit: pass
m=mm=0; ex=[]
for atoi in range(0,32):
    try: _,_,creates=tm.run(atoi)
    except Exception: continue
    mags=[c for cr in creates for c in cr]
    want=min(atoi,10)  # hypothesis: tame magnitude clamps at 10
    if want in mags: m+=1
    else:
        mm+=1
        if len(ex)<8: ex.append((atoi,want,[x for x in mags if x<50]))
print(f"tame clamp 0x25826: {m} match (min(atoi,10) present), {mm} mismatch")
if ex: print("mismatches (atoi,want,small_mags):",ex)
