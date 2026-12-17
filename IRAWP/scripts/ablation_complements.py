"""Ablation : delai median / 95e centile des alertes (IRAWP complet et sans priorites) et nombre de simulations ou l'alerte de niveau 0 est recue (G).
Usage : python3 ablation_complements.py <Castalia>"""
import re,sys,glob,json,statistics as st
import sys
B=sys.argv[1]+'/Simulations/'
def run(d, G=False):
    m=json.load(open(d+'/meta.json')); rep={int(k):v for k,v in m['repliques'].items()}
    al=set((c,k) for c in m['alertes'] for k in range(m['un_sur']-1,m['paquets'],m['un_sur']))
    lat=[];l0=[];first=[];lv=[]
    for f in sorted(glob.glob(d+'/runs/*/Castalia-Trace.txt')):
        t0={};got={};s=r=None;rf=None
        for line in open(f):
            x=re.match(r'(\S+)\s+SN\.node\[(\d+)\]\.(\S+)\s+(.*)',line)
            if not x: continue
            t,n,txt=float(x[1]),int(x[2]),x[4]
            if (a:=re.match(r'Sending packet #(\d+)',txt)): t0[n,int(a[1])]=t
            elif n==0 and (a:=re.match(r'Received packet #(\d+) from node (\d+)',txt)): got.setdefault((rep.get(int(a[2]),int(a[2])),int(a[1])),1000*(t-t0[int(a[2]),int(a[1])]))
            elif (a:=re.match(r'DELIVERED (\d+) (\d+)',txt)): got.setdefault((rep.get(int(a[1]),int(a[1])),int(a[2])),1000*(t-t0[int(a[1]),int(a[2])]))
            if txt.startswith('LEVEL0 SENT'): s=t
            elif txt.startswith('LEVEL0 RECEIVED'): r=t
        v=sorted(got[a] for a in al if a in got); lat+=v
        if s is not None and r is not None: l0.append(1000*(r-s))
        lv.append(100*sum(a in got for a in al)/len(al))
    lat.sort()
    return (st.median(lat),lat[int(.95*len(lat))],len(l0)) if lat else None
for sc in 'BE':
    for p,d in (('complet',f'pannes_irawp_{sc}'),('nopriority',f'abl_nopriority_{sc}')):
        print(sc,p,'delai alertes med/p95 ms, n_runs_L0:',[round(x,1) if isinstance(x,float) else x for x in run(B+d)])
for p,d in (('complet(G)','pannes_irawp_G'),('nothermal(G)','abl_nothermal_G')):
    r=run(B+d); print(p,'alertes G',r)
import subprocess
for d in ('pannes_irawp_G','abl_nothermal_G'):
    n=sum(1 for f in glob.glob(B+d+'/runs/*/Castalia-Trace.txt') if 'LEVEL0 RECEIVED' in open(f).read())
    print(d,'runs avec alerte niveau 0 recue:',n,'/10')
