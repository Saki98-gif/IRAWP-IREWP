"""Compte, pour IRAWP, les rapports de voisin en panne (LINKFAIL) vrais (noeud reellement en panne) et faux, et les reprises du sink secondaire.
Usage : python3 rapports_voisins.py <Castalia> <scenarios, ex. ABCDEF>"""
import sys,re,glob
C=sys.argv[1]+'/Simulations/'
for sc in sys.argv[2]:
    d=C+f'pannes_irawp_{sc}'
    morts=[int(n) for n in re.findall(r'SN\.node\[(\d+)\]\.ResourceManager\.failAt',open(d+'/omnetpp.ini').read())]
    for f in sorted(glob.glob(d+'/runs/*/Castalia-Trace.txt')):
        vrai=faux=tk=0
        for l in open(f):
            if 'LINKFAIL' in l:
                m=re.search(r'LINKFAIL (\d+) (\d+)',l); t=float(l.split()[0])
                if int(m[2]) in morts and t>=250: vrai+=1
                else: faux+=1
            elif 'TAKEOVER' in l: tk+=1
        print(sc,f.split('/')[-2],'vrai',vrai,'faux',faux,'takeover',tk)
