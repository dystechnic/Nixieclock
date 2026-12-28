import pcbnew as p, re
def pads(b,refs,ox,oy):
    r={}
    for fp in b.GetFootprints():
        if fp.GetReference() in refs:
            for d in fp.Pads(): r[(round(p.ToMM(d.GetPosition().x)-ox,2),round(p.ToMM(d.GetPosition().y)-oy,2))]=d.GetNetname()
    return r
m=pads(p.LoadBoard('buismodule.kicad_pcb'),['J1','J2'],11,14.5); h=p.LoadBoard('hoofdprint.kicad_pcb')
for n,x in enumerate([18,42,80,104],1):
    s=pads(h,[f'X{n}A',f'X{n}B'],x,17)
    ren={k:re.sub(r'^(K|AN|LEDA|LEDK)1',rf'\g<1>{n}',v) for k,v in m.items()}
    assert s==ren and len(s)==14, (n,s,ren)
    flipped={(-k[0],-k[1]) for k in s}; print('module',n,'OK; 180 graden gedraaid passende pennen:',len(flipped&set(s)))
