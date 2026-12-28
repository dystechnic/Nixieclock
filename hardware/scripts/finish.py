#!/usr/bin/env python3
"""SES importeren, GND-vlak op B.Cu, DRC-regels (incl. HV) en controle."""
import json, re, pcbnew as p

def parse(t):
    st=[[]]
    for tok in re.findall(r'\(|\)|"[^"]*"|[^\s()]+',t):
        if tok=='(': st.append([])
        elif tok==')': x=st.pop(); st[-1].append(x)
        else: st[-1].append(tok.strip('"'))
    return st[0][0]
def kids(x,k): return [c for c in x if isinstance(c,list) and c and c[0]==k]
def import_ses(b,path):
    # KiCad 7 kan SES alleen via de GUI importeren; daarom zelf inlezen
    t=open(path).read().replace('(string_quote ")','')
    r=kids(parse(t),'routes')[0]; res=kids(r,'resolution')[0]; k=1000/float(res[2])  # nm per eenheid
    P=lambda x,y: p.VECTOR2I(int(float(x)*k),int(-float(y)*k))
    for net in kids(kids(r,'network_out')[0],'net'):
        ni=b.FindNet(net[1]); assert ni,net[1]
        for w in kids(net,'wire'):
            path_=kids(w,'path')[0]; layer=b.GetLayerID(path_[1]); c=path_[3:]
            pts=[P(c[i],c[i+1]) for i in range(0,len(c),2)]
            for a,z in zip(pts,pts[1:]):
                tr=p.PCB_TRACK(b); tr.SetStart(a); tr.SetEnd(z); tr.SetLayer(layer)
                tr.SetWidth(int(float(path_[2])*k)); tr.SetNet(ni); b.Add(tr)
        for v in kids(net,'via'):
            o=p.PCB_VIA(b); o.SetPosition(P(v[2],v[3])); o.SetWidth(p.FromMM(.8 if '800' in v[1] else .6))
            o.SetDrill(p.FromMM(.4 if '800' in v[1] else .3)); o.SetNet(ni); b.Add(o)

for n in ('hoofdprint','buismodule','stuurprint'):
    pro=json.load(open(n+'.kicad_pro'))
    base=dict(pro['net_settings']['classes'][0]); base.update(clearance=0.2,track_width=0.3)
    hv=dict(base,name='HV',clearance=0.6,track_width=0.25)
    pro['net_settings']['classes']=[base,hv]
    pro['net_settings']['netclass_patterns']=[{'netclass':'HV','pattern':x} for x in ('HV','NEK','NEA*','AN*','K1_*','K2_*','K3_*','K4_*')]
    json.dump(pro,open(n+'.kicad_pro','w'),indent=1)
    saved=open(n+'.kicad_pro').read()
    b=p.LoadBoard(n+'.kicad_pcb'); import_ses(b,n+'.ses')
    z=p.ZONE(b); z.SetLayer(p.B_Cu); z.SetNet(b.FindNet('GND')); z.SetLocalClearance(p.FromMM(.8))
    z.SetMinThickness(p.FromMM(.25)); z.SetIslandRemovalMode(p.ISLAND_REMOVAL_MODE_ALWAYS)
    bb=b.GetBoardEdgesBoundingBox(); o=z.Outline(); o.NewOutline()
    for x,y in [(bb.GetLeft(),bb.GetTop()),(bb.GetRight(),bb.GetTop()),(bb.GetRight(),bb.GetBottom()),(bb.GetLeft(),bb.GetBottom())]: o.Append(x,y)
    b.Add(z); p.ZONE_FILLER(b).Fill(b.Zones()); p.SaveBoard(n+'.kicad_pcb',b)
    open(n+'.kicad_pro','w').write(saved)
    b=p.LoadBoard(n+'.kicad_pcb'); p.WriteDRCReport(b,n+'_drc.txt',p.EDA_UNITS_MILLIMETRES,True)
