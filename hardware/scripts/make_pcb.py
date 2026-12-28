#!/usr/bin/env python3
"""Genereert beide printen (KiCad 7). Gebruik: make_pcb.py build | finish"""
import sys, csv, collections, pcbnew as p
LIB='/usr/share/kicad/footprints/'
V=lambda x,y: p.VECTOR2I(p.FromMM(x),p.FromMM(y))
BOM=[]
class Board:
    def __init__(s,name,w,h):
        s.name,s.w,s.h=name,w,h; s.b=p.BOARD(); s.nets={}
        for a,c in [((0,0),(w,0)),((w,0),(w,h)),((w,h),(0,h)),((0,h),(0,0))]:
            l=p.PCB_SHAPE(s.b); l.SetShape(p.SHAPE_T_SEGMENT); l.SetStart(V(*a)); l.SetEnd(V(*c))
            l.SetLayer(p.Edge_Cuts); l.SetWidth(p.FromMM(.1)); s.b.Add(l)
    def net(s,n):
        if n not in s.nets:
            s.nets[n]=p.NETINFO_ITEM(s.b,n); s.b.Add(s.nets[n])
        return s.nets[n]
    def add(s,fp,ref,val,x,y,nets,rot=0,back=False,desc=None):
        fp.SetReference(ref); fp.SetValue(val); fp.SetPosition(V(x,y)); s.b.Add(fp)
        fp.SetOrientationDegrees(rot)
        if back: fp.Flip(V(x,y),False)
        for pad in fp.Pads():
            n=nets.get(pad.GetNumber())
            if n: pad.SetNet(s.net(n))
        if desc: BOM.append((s.name,ref,val,desc))
    def lib(s,f,ref,val,x,y,nets,**k):
        l,n=f.split(':'); fp=p.FootprintLoad(LIB+l+'.pretty',n); assert fp,f
        s.add(fp,ref,val,x,y,nets,**k)
    def text(s,t,x,y,size=1.5):
        o=p.PCB_TEXT(s.b); o.SetText(t); o.SetPosition(V(x,y)); o.SetLayer(p.F_SilkS)
        o.SetTextSize(V(size,size)); o.SetTextThickness(p.FromMM(size*.15)); s.b.Add(o)
    def holes(s):
        for i,(x,y) in enumerate([(3.5,3.5),(s.w-3.5,3.5),(3.5,s.h-3.5),(s.w-3.5,s.h-3.5)]):
            s.lib('MountingHole:MountingHole_3.2mm_M3',f'H{i+1}','M3',x,y,{})

# IN-14: posities t.o.v. buiscentrum (mm), bovenaanzicht. Bron: judge2005 Nixie libs (0,1 mil)
IN14={'A':(0,2436),'LHDP':(1132,2157),'1':(2005,1384),'2':(2419,293),'3':(2278,-864),'4':(1616,-1824),
 '5':(583,-2366),'6':(-583,-2366),'7':(-1616,-1824),'8':(-2278,-864),'9':(-2419,293),'0':(-2005,1384),'RHDP':(-1132,2157)}
def in14(b):
    fp=p.FOOTPRINT(b.b)
    for n,(x,y) in IN14.items():
        d=p.PAD(fp); d.SetNumber(n); d.SetShape(p.PAD_SHAPE_CIRCLE); d.SetAttribute(p.PAD_ATTRIB_PTH)
        d.SetSize(V(1.5,1.5)); d.SetDrillSize(V(.9,.9)); d.SetLayerSet(d.PTHMask())
        d.SetPos0(V(x*.00254,y*.00254)); d.SetPosition(V(x*.00254,y*.00254)); fp.Add(d)
    c=p.FP_SHAPE(fp,p.SHAPE_T_CIRCLE); c.SetStart0(V(0,0)); c.SetEnd0(V(9.5,0)); c.SetLayer(p.F_SilkS)
    c.SetWidth(p.FromMM(.15)); c.SetDrawCoord(); fp.Add(c)
    return fp

R='Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal'
RP='Resistor_THT:R_Axial_DIN0309_L9.0mm_D3.2mm_P12.70mm_Horizontal'
C='Capacitor_THT:C_Disc_D5.0mm_W2.5mm_P5.00mm'
def dip(b,ref,val,x,y,pins,desc,rot=0):
    b.lib('Package_DIP:DIP-16_W7.62mm_Socket',ref,val,x,y,{str(k):v for k,v in pins.items()},desc=desc,rot=rot)
def sig(i): return ('GND' if i>=23 else '5V' if i==22 else 'COLON' if i==21 else f'LEDK{i-16}' if i>16 else f'D{i-1}')

W,H_=122,56
TX=[18,42,80,104]; TY=17                       # buiscentra op de hoofdprint
SOCK='Connector_PinSocket_2.54mm:PinSocket_1x07_P2.54mm_Vertical'
HDR='Connector_PinHeader_2.54mm:PinHeader_1x07_P2.54mm_Vertical'
def rows(n):
    # (dx eerste pen, dy, nets). Onderste rij 1,27 mm verschoven: module past maar op een manier
    return [(-7.62,-12.7,[f'K{n}_8',f'K{n}_7',f'K{n}_6',f'K{n}_5',f'K{n}_4',f'K{n}_3',f'LEDA{n}']),
            (-6.35,12.7,[f'K{n}_9',f'K{n}_0',f'AN{n}',f'LEDK{n}',f'K{n}_1',f'K{n}_2',None])]
def row(b,f,ref,val,x,y,nets,back=False,desc=None):
    l,name=f.split(':'); fp=p.FootprintLoad(LIB+l+'.pretty',name)
    b.add(fp,ref,val,x,y,{},rot=90,back=back,desc=desc)
    for pad in fp.Pads():                       # net op positie toekennen, onafhankelijk van spiegeling
        i=round((p.ToMM(pad.GetPosition().x)-x)/2.54); assert 0<=i<7
        if nets[i]: pad.SetNet(b.net(nets[i]))

def module(n=1):
    b=Board('buismodule',22,29); cx,cy=11,14.5
    nets={'A':f'AN{n}'}; nets.update({str(d):f'K{n}_{d}' for d in range(10)})
    fp=in14(b)
    for pad in fp.Pads(): pad.SetSize(V(1.4,1.4))
    b.add(fp,'V1','IN-14',cx,cy,nets)
    b.lib('LED_THT:LED_D5.0mm','D1','Blauw 5mm',cx-1.27,cy,{'1':f'LEDK{n}','2':f'LEDA{n}'})
    for k,(dx,dy,nn) in enumerate(rows(n)):
        row(b,HDR,f'J{k+1}','pinstrip 1x7',cx+dx,cy+dy,nn,back=True)
    return b

def tube_board():
    b=Board('hoofdprint',W,H_); b.holes()
    ID1={0:16,1:15,2:8,3:9,4:13,5:14,6:11,7:10,8:1,9:2}
    for t,x in enumerate(TX):
        n=t+1
        for k,(dx,dy,nn) in enumerate(rows(n)):
            row(b,SOCK,f'X{n}{"AB"[k]}','socket 1x7',x+dx,TY+dy,nn,desc='Gedraaide female pinstrip 1x7')
        b.lib(RP,f'R{n}','15k 0.5W',x-6.35,23,{'1':'HV','2':f'AN{n}'},desc='Anodeweerstand, metaalfilm')
        b.lib(R,f'R{n+4}','100R',x-5.08,11,{'1':'5V','2':f'LEDA{n}'},desc='Weerstand LED')
        b.lib('Resistor_THT:R_Array_SIP5',f'RN{n}','10k',x-5.08,17,
              {'1':'5V','2':f'D{t*4}','3':f'D{t*4+1}','4':f'D{t*4+2}','5':f'D{t*4+3}'},desc='Weerstandsnetwerk 4x10k SIP5 (gemeenschappelijk)')
        pins={3:f'D{t*4}',6:f'D{t*4+1}',7:f'D{t*4+2}',4:f'D{t*4+3}',5:'5V',12:'GND'}
        pins.update({pin:f'K{n}_{d}' for d,pin in ID1.items()})
        dip(b,f'U{n}','K155ID1',x-8.89,42.5,pins,'Nixiedriver K155ID1 (of SN74141) + DIP16-voet',rot=90)
        b.lib(C,f'C{n}','100nF',x-2.5,47,{'1':'5V','2':'GND'},desc='Keramische condensator')
    for i,y in enumerate([11,23]):
        b.lib('Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical',f'NE{i+1}','INS-1 / NE-2',61,y-1.27,
              {'1':f'NEA{i+1}','2':'NEK'},desc='Neonlampje (dubbele punt)')
    b.lib(RP,'R9','270k 0.5W',54.65,4,{'1':'HV','2':'NEA1'},desc='Weerstand neon')
    b.lib(RP,'R10','270k 0.5W',54.65,17,{'1':'HV','2':'NEA2'},desc='Weerstand neon')
    b.lib('Package_TO_SOT_THT:TO-92_Inline_Wide','Q1','MPSA42',58.5,31,{'1':'GND','2':'BASE','3':'NEK'},desc='NPN 300 V (controleer E-B-C)')
    b.lib(R,'R11','10k',55.9,35.5,{'1':'COLON','2':'BASE'},desc='Basisweerstand')
    b.lib(R,'R12','100k',55.9,40,{'1':'BASE','2':'GND'},desc='Pulldown')
    b.lib(RP,'R13','1M 0.5W',54.65,45,{'1':'HV','2':'GND'},desc='Ontlaadweerstand HV')
    b.lib('Connector_IDC:IDC-Header_2x12_P2.54mm_Vertical','J1','Lintkabel 24p',47,49.5,
          {str(i):sig(i) for i in range(1,25)},rot=90,back=True,desc='Boxheader 2x12 (onderzijde)')
    b.lib('Connector_JST:JST_XH_B2B-XH-A_1x02_P2.50mm_Vertical','J2','HV IN',96,52,{'1':'HV','2':'GND'},back=True,desc='JST XH 2-polig (onderzijde)')
    b.text('170V!',113,52,1.5); b.text('NIXIE v2',11,52,1.2)
    return b

def ctrl_board():
    b=Board('stuurprint',W,H_); b.holes()
    S='Connector_PinSocket_2.54mm:PinSocket_1x19_P2.54mm_Vertical'
    b.lib(S,'J2','ESP32 rechts',8,14,{'1':'GND','2':'SER','3':'SCL','6':'SDA','7':'GND','9':'SCK','11':'RCK','12':'OE'},rot=90,desc='Female header 1x19')
    b.lib(S,'J1','ESP32 links',8,39.4,{'1':'3V3','7':'COLON','8':'LED4','9':'LED1','10':'LED2','11':'LED3','14':'GND','19':'5V'},rot=90,desc='Female header 1x19')
    for c,(x,ser,out) in enumerate([(64,'SER','CHAIN'),(77,'CHAIN',None)]):
        o=c*8
        pins={15:f'D{o}',8:'GND',10:'5V',11:'SCK',12:'RCK',13:'OE',14:ser,16:'5V'}
        pins.update({i:f'D{o+i}' for i in range(1,8)})
        if out: pins[9]=out
        dip(b,f'U{c+1}','74HCT595',x,6,pins,'Schuifregister 74HCT595 (HCT!) + voet')
        b.lib(C,f'C{c+1}','100nF',x+1,30,{'1':'5V','2':'GND'},desc='Keramische condensator')
    pins={8:'GND',9:'5V'}
    for i in range(4): pins[i+1]=f'LED{i+1}'; pins[16-i]=f'LEDK{i+1}'
    dip(b,'U3','ULN2003A',91,6,pins,'LED-driver ULN2003A + voet')
    b.lib(R,'R1','10k',20,26,{'1':'3V3','2':'OE'},desc='Pull-up OE (buizen uit bij opstarten)')
    b.lib('Connector_BarrelJack:BarrelJack_Horizontal','J3','12V DC',108,39,{'1':'VIN','2':'GND','3':'GND'},rot=180,desc='DC-jack 5,5/2,1 mm')
    b.lib('Capacitor_THT:C_Disc_D7.5mm_W5.0mm_P5.00mm','F1','PTC 1.1A',98,44,{'1':'VIN','2':'VF'},desc='Polyfuse 1,1 A, min. 16 V')
    b.lib('Diode_THT:D_DO-201AD_P15.24mm_Horizontal','D1','1N5822',88,37,{'2':'VF','1':'12V'},desc='Ompoolbeveiliging')
    b.lib('Capacitor_THT:CP_Radial_D6.3mm_P2.50mm','C3','47uF 25V',110,14,{'1':'12V','2':'GND'},desc='Elco')
    b.lib('Converter_DCDC:Converter_DCDC_RECOM_R-78E-0.5_THT','U4','R-78E5.0-1.0',108,25,{'1':'12V','2':'GND','3':'5V'},desc='Schakelregelaar 5 V 1 A (SIP3)')
    b.lib('Capacitor_THT:CP_Radial_D6.3mm_P2.50mm','C4','100uF 16V',91,29.5,{'1':'5V','2':'GND'},desc='Elco')
    Hh='Connector_PinHeader_2.54mm:PinHeader_1x%02d_P2.54mm_Vertical'
    b.lib(Hh%4,'J4','RTC: 3V3 GND SDA SCL',62,35,{'1':'3V3','2':'GND','3':'SDA','4':'SCL'},rot=90,desc='Header naar DS3231-module')
    b.lib(Hh%4,'J5','HVmod: 12V GND GND HV',83,43,{'1':'12V','2':'GND','3':'GND','4':'HV'},rot=90,desc='Header naar NCH8200HV')
    b.lib('Connector_JST:JST_XH_B2B-XH-A_1x02_P2.50mm_Vertical','J6','HV UIT',96,51,{'1':'HV','2':'GND'},desc='JST XH 2-polig')
    b.lib('Connector_IDC:IDC-Header_2x12_P2.54mm_Vertical','J7','Lintkabel 24p',47,50,{str(i):sig(i) for i in range(1,25)},rot=90,desc='Boxheader 2x12 + lintkabel')
    b.text('12V GND GND HV',87,46.5,1); b.text('170V!',108,52,1.5); b.text('NIXIE v2',22,49,1.2); b.text('< ANTENNE',14,34,1)
    return b

HVNET=lambda n: n in('HV','NEK') or n.startswith(('AN','K1_','K2_','K3_','K4_','NEA'))
def classes(path,nets):
    """Zet HV- en voedingsklassen in de Specctra DSN voor de autorouter."""
    s=open(path).read()
    hv=[n for n in nets if HVNET(n)]; pw=[n for n in nets if n in('5V','12V','VIN','VF','GND','3V3')]
    rest=[n for n in nets if n not in hv+pw]
    def cl(name,ns,w,c,via):
        q=' '.join(f'"{n}"' if '-' in n else n for n in ns)
        return f'    (class {name} {q} (circuit (use_via "{via}")) (rule (width {w}) (clearance {c})))\n'
    via=s[s.index('(via "')+6:].split('"')[0]
    i=s.index('    (class '); j=s.index('\n  )\n  (wiring',i)
    block=cl('lv',rest,300,200.1,via)+cl('pwr',pw,500,200.1,via)+(cl('hv',hv,250,600,via) if hv else '')
    open(path,'w').write(s[:i]+block.rstrip('\n')+s[j:])

if __name__=='__main__':
    for b in (tube_board(),module(),ctrl_board()):
        p.SaveBoard(f'{b.name}.kicad_pcb',b.b)
        assert p.ExportSpecctraDSN(b.b,f'{b.name}.dsn'); classes(f'{b.name}.dsn',list(b.nets))
    g=collections.defaultdict(list)
    for board,ref,val,desc in BOM: g[(board,val,desc)].append(ref)
    with open('BOM.csv','w',newline='') as f:
        w=csv.writer(f,delimiter=';'); w.writerow(['Print','Aantal','Waarde','Referenties','Omschrijving'])
        for (bd,val,desc),refs in g.items(): w.writerow([bd,len(refs),val,' '.join(refs),desc])
        for val,desc,n in [('IN-14','Nixiebuis',4),('Blauw 5mm','LED, diffuus',4),('pinstrip 1x7','Gedraaide male pinstrip, onderzijde module',8),('buismodule-print','22 x 29 mm',4)]:
            w.writerow(['buismodules',n,val,'',desc])
        for val,desc,n in [('ESP32-DevKitC V4','WROOM-32E, 38 pins, 25,4 mm rijafstand',1),('NCH8200HV','HV-module 170 V',1),
          ('DS3231','RTC-module (klein model)',1),('12V 1A','Voedingsadapter',1),('Lintkabel 24-aderig','2x IDC 2x12, ca. 15 cm',1),
          ('M3 x 35 mm','Afstandsbussen tussen de printen, plus bouten',4)]:
            w.writerow(['los',n,val,'',desc])
