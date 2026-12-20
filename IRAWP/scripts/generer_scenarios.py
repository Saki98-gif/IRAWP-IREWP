#!/usr/bin/env python3
"""Scenarios A-F et H de l'article (tableau 1) sur ses deux architectures, pour lator, health, irawp.
Usage : python3 generer_scenarios.py <dossier Castalia>"""
import math, sys, os, json
castalia = sys.argv[1]
# Positions (x, z) en m estimees d'apres la figure 2 de l'article
POS = {'P':(0.03,1.02),'S':(-0.04,0.95),'1':(-0.26,0.98),'2':(0.08,1.34),'2s':(0.08,1.39),'3':(0.26,0.98),
 '4':(-0.07,1.66),'5':(-0.27,1.23),'6':(-0.08,1.11),'7':(-0.08,1.37),'8':(-0.09,0.08),'9':(0.0,1.73),
 '10':(0.27,1.23),'11':(0.08,1.10),'11s':(0.08,1.15),'12':(-0.11,0.50),'13':(-0.03,1.48)}
ARCH1 = ['P','S']+[str(i) for i in range(1,12)]+['2s','11s','12','13']
ARCH2 = ['P','S','2','3','5','6','7','10','11','2s','11s']
# scenario : (architecture, noeuds en panne, noeuds envoyant des alertes)  -- tableau 1
SCEN = {'A':(ARCH1,[],['11','2']), 'B':(ARCH1,['2','11'],['2']), 'C':(ARCH1,['P'],['5']),
        'D':(ARCH2,[],['7']), 'E':(ARCH2,['11'],['11']), 'F':(ARCH2,['P'],['6']),
        # H : panne du sink principal en Arch1 avec alertes de niveau 2 (capteurs critiques 11 et 2, comme en A)
        'H':(ARCH1,['P'],['11','2']),
        # K : controle de H (hors article) = H avec des alertes de niveau 1 (sans diffusion) envoyees par les memes capteurs 11 et 2
        'K':(ARCH1,['P'],['11','2'])}
NIVEAU1 = {'K'}   # scenarios dont les emetteurs d'alertes sont configures en niveau 1 (criticalSensor = false)
# HYPOTHESES (absentes de l'article)
DEBIT, DUREE, T_PANNE, UN_SUR = 2, 505, 250, 10
CRITIQUES, REPLIQUES = {'2','11'}, {'2s':'2','11s':'11'}
def PL(a, b): return 60.0 + 19.1*math.log10(math.dist(POS[a], POS[b]))   # ajustement de ajuster_affaiblissement.py

for sc, (noeuds, pannes, alertes) in SCEN.items():
    num = {n: i for i, n in enumerate(noeuds)}
    capteurs = [n for n in noeuds if n.isdigit() and n not in ('12','13')]
    for proto in ('lator','health','irawp'):
        d = os.path.join(castalia,'Simulations',f'pannes_{proto}_{sc}'); os.makedirs(d, exist_ok=True)
        with open(d+'/pathLossMap.txt','w') as f:
            for a in noeuds: f.write(f'{num[a]}>' + ','.join(f'{num[b]}:{PL(a,b):.1f}' for b in noeuds if b!=a) + '\n')
        ini = f'''[General]
include ../Parameters/Castalia.ini
repeat = 10
sim-time-limit = {DUREE}s
SN.numNodes = {len(noeuds)}
SN.node[*].ResourceManager.baselineNodePower = 0
SN.wirelessChannel.pathLossMapFile = "pathLossMap.txt"
SN.wirelessChannel.temporalModelParametersFile = "../Parameters/WirelessChannel/BANmodels/TemporalModel.txt"
SN.node[*].Communication.Radio.RadioParametersFile = "../Parameters/Radio/BANRadio.txt"
SN.node[*].Communication.Radio.symbolsForRSSI = 16
SN.node[*].Communication.Radio.mode = "high"
SN.node[0].Communication.Radio.TxOutputPower = "-10dBm"
SN.node[1..].Communication.Radio.TxOutputPower = "-20dBm"
SN.node[*].Communication.MACProtocolName = "BaselineBANMac"
SN.node[*].Communication.MAC.phyDataRate = 1024
SN.node[0].Communication.MAC.isHub = true
SN.node[*].Communication.MAC.macBufferSize = 48
SN.node[1..].Communication.MAC.isRelay = true
SN.node[*].Communication.MAC.relayPar = 0
SN.node[*].Communication.MAC.preConnected = true
SN.node[*].Communication.Routing.netBufferSize = 32
SN.node[*].TemperatureManager.exportTemperatureHistory = false
SN.node[*].TemperatureManager.riseTemperatureLimit = 0.00175
SN.node[*].ApplicationName = "ThroughputTest"
SN.node[*].Application.startupDelay = 1
SN.node[*].Application.constantDataPayLoad = 100
SN.node[*].Application.maxPackets = {DEBIT*500}
SN.node[*].Application.collectTraceInfo = true
'''
        if proto == 'lator':
            ini += 'SN.node[*].Communication.RoutingProtocolName = "LatorRouting"\nSN.node[*].Communication.Routing.allowedHelloLoss = 2\n'
        else:
            ini += f'SN.node[*].Communication.RoutingProtocolName = "WbanRouting"\nSN.node[*].Communication.Routing.protocol = "{proto.upper()}"\n'
        for n in noeuds:
            primaire = REPLIQUES.get(n, n)
            if n in capteurs or (n in REPLIQUES and proto == 'irawp'):
                ini += f'SN.node[{num[n]}].Application.packet_rate = {DEBIT}\n'
            if proto != 'lator' and primaire in alertes and (n in capteurs or n in REPLIQUES):
                ini += f'SN.node[{num[n]}].Communication.Routing.alertEvery = {UN_SUR}\n'
                ini += f'SN.node[{num[n]}].Communication.Routing.criticalSensor = {str(primaire in CRITIQUES and sc not in NIVEAU1).lower()}\n'
        if proto == 'irawp':
            ini += f'SN.node[{num["S"]}].Communication.Routing.secondarySink = true\nSN.node[{num["S"]}].Communication.Routing.collectTraceInfo = true\n'
            for r, p in REPLIQUES.items(): ini += f'SN.node[{num[r]}].Communication.Routing.replicaOf = {num[p]}\n'
        for n in pannes: ini += f'SN.node[{num[n]}].ResourceManager.failAt = {T_PANNE}\n'
        open(d+'/omnetpp.ini','w').write(ini)
        json.dump({'capteurs':[num[n] for n in capteurs], 'repliques':{num[r]:num[p] for r,p in REPLIQUES.items() if r in num},
                   'alertes':[num[n] for n in alertes], 'S':num['S'], 'paquets':DEBIT*500, 'un_sur':UN_SUR, 'panne':T_PANNE}, open(d+'/meta.json','w'))

# Scenario G : test de l'alerte de niveau 0 (IRAWP seul) = D + surchauffe forcee du capteur 11 a t=250 s
import shutil
base, g = (os.path.join(castalia,'Simulations',f'pannes_irawp_{x}') for x in 'DG')
os.makedirs(g, exist_ok=True)
for f in ('pathLossMap.txt','meta.json','omnetpp.ini'): shutil.copy(os.path.join(base,f), os.path.join(g,f))
with open(os.path.join(g,'omnetpp.ini'),'a') as f:
    f.write(f"\nSN.node[{ARCH2.index('11')}].Communication.Routing.overheatAt = {T_PANNE}\nSN.node[*].Communication.Routing.collectTraceInfo = true\n")

# Trace de routage (necessaire a comparer.py) pour HEALTH et IRAWP ; IRAWP : le sink secondaire (noeud 1)
# ecoute les donnees envoyees au sink principal
for x in 'ABCDEFGHK':
    for p in ('health','irawp'):
        ini = os.path.join(castalia,'Simulations',f'pannes_{p}_{x}','omnetpp.ini')
        if not os.path.exists(ini): continue
        txt = open(ini).read()
        with open(ini,'a') as f:
            if p == 'irawp' and 'MAC.overhear' not in txt: f.write("\nSN.node[1].Communication.MAC.overhear = true")
            if 'SN.node[*].Communication.Routing.collectTraceInfo' not in txt: f.write("\nSN.node[*].Communication.Routing.collectTraceInfo = true\n")
