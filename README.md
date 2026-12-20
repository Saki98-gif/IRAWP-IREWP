# Routage tolérant aux pannes pour WBAN : IRAWP, HEALTH, LATOR (OMNeT++ 4.6 / BNS-Framework)

Code de simulation accompagnant l'article sur IRAWP (protocole de routage intra-WBAN tolérant aux pannes).
Il compare trois protocoles sur deux architectures de WBAN, avec ou sans panne (scénarios A à F et H du tableau 1 de l'article)
et teste l'alerte de niveau 0 (scénario G).

> Ce dépôt est un **complément** de [BNS-Framework](https://github.com/midiacom/BNS-Framework) (basé sur Castalia) :
> le code de BNS n'est pas recopié ici, il est téléchargé puis modifié par `patches/bns.patch`.

## Contenu
| Dossier | Rôle |
|---|---|
| `src/wbanRouting/` | Module de routage écrit pour l'étude : IRAWP et HEALTH (`WbanRouting.cc/.h/.ned`, paquet `WbanRoutingPacket.msg`). LATOR est celui fourni par BNS. |
| `patches/bns.patch` | Modifications apportées aux fichiers de BNS (voir plus bas). |
| `patches/overflow.patch` | À appliquer après `bns.patch` : contrôle de débordement du tampon MAC (paramètres `pushOut` et `alertCap`, **désactivés par défaut**, donc sans effet sur les scénarios A à H). |
| `simulations/` | Les configurations : `pannes_<lator\|health\|irawp>_<A..F,H>`, `pannes_irawp_G` les 17 variantes d'ablation `abl_<variante>_<scénario>` et les 18 dossiers de charge `charge_<noprio|prio|ovf>_<débit>` (`omnetpp.ini`, `pathLossMap.txt`, `meta.json`). |
| `scripts/` | Installation, génération des scénarios, lancement, calcul des métriques. |
| `results/` | `resultats_pannes.txt` : résultats de l'article (10 répétitions, moyenne ± IC 95 %) ; `resultats_ablation.txt` : étude d'ablation ; `resultats_charge.txt` : effet des priorités sous charge croissante ; `mesures/` : énergie et température de chaque répétition. |

## Reproduire
Testé sous Ubuntu 24.04 (Docker possible sur Mac). Prérequis : `g++ make bison flex git perl python3`.

    bash scripts/installer_bns.sh                      # OMNeT++ 4.6 + BNS dans ./wban  (long : compilation)
    bash scripts/reproduire.sh $PWD/wban/BNS-Framework/Castalia

Essai rapide (environ 1 min) : `N=1 SCEN="A D" PROTOS="irawp health" SCEN_CMP=AD bash scripts/reproduire.sh ...`
Le test complet (3 protocoles × 6 scénarios × 10 répétitions) dure plusieurs heures.
Scénario H (panne du sink, alertes de niveau 2) : `SCEN=H bash scripts/lancer.sh <Castalia> <protocole>`, résultats dans `results/resultats_pannes_H.txt`.
Scénario K (contrôle de H, hors article : mêmes émetteurs 11 et 2 mais alertes de niveau 1) : `SCEN=K bash scripts/lancer.sh <Castalia> irawp`, résultats dans `results/resultats_pannes_K.txt`.
Figures de livraison, d'alertes et de température (A à F et H) : `python3 scripts/tracer_figures.py results <dossier de sortie>` (matplotlib, police Inter).
Scénario G (alerte de niveau 0) : `SCEN=G bash scripts/lancer.sh <Castalia> irawp`.
Les traces (`Castalia-Trace.txt`, ~24 Mo par simulation) ne sont pas versionnées ; elles sont recréées à l'exécution.
`scripts/generer_scenarios.py` régénère le dossier `simulations/` ; `scripts/ajuster_affaiblissement.py` donne l'ajustement
PL(d) = 60,0 + 19,1·log10(d) dB utilisé pour le canal.

**Étude d'ablation** (IRAWP complet contre une variante où un seul mécanisme est désactivé ; scénarios B, C, E, F, et G pour le thermique) :

    python3 scripts/generer_ablation.py <Castalia>     # crée simulations/abl_* à partir de pannes_irawp_*
    bash scripts/lancer_ablation.sh <Castalia>         # 17 dossiers x 10 répétitions, environ 1 h
    python3 scripts/comparer_ablation.py <Castalia> BCEFG
    python3 scripts/ablation_complements.py <Castalia> # délai des alertes, alerte de niveau 0 (G)

**Priorités sous charge croissante** (IRAWP, architecture 2, sans panne ; 5 à 20 paquets/s : 105 s ; 50 à 200 paquets/s : 35 s ; 10 répétitions dans tous les cas). Trois variantes : `noprio` (`priorities=false`, files FIFO), `prio` (priorités seules, tampon MAC en queue de file) et `ovf` (priorités + contrôle de débordement du tampon MAC : `pushOut=true`, `alertCap=8`) :

    python3 scripts/generer_charge.py <Castalia>
    bash scripts/lancer_charge.sh <Castalia> [débits]
    python3 scripts/comparer_charge.py <Castalia> [débits]

Contrôle de débordement (`patches/overflow.patch`) : quand la file d'émission du MAC est pleine, une alerte arrivante prend la place du paquet le moins prioritaire (le plus récent de son rang) au lieu d'être jetée (`pushOut`) ; et au plus `alertCap` alertes (rang >= 2) peuvent attendre en même temps, les suivantes étant refusées. Il est désactivé par défaut. Vérification à charge normale (scénarios A, C, D, H, 5 répétitions, `pushOut=true`, `alertCap=8`) : livraison identique pour C et D, et à 0,2 point près pour A et H ; délais inchangés.

Résultat : jusqu'à 20 paquets/s aucun effet mesurable (les files ne se remplissent pas). De 50 à 200 paquets/s (réseau saturé), les priorités maintiennent le délai médian des alertes sous 60 ms contre 1,3 à 1,6 s en FIFO, mais ne protègent pas leur livraison (85 %, 36 %, 17 %) car le tampon MAC plein jette les alertes arrivantes. Avec le contrôle de débordement, 100 %, 99 % et 89 % des alertes sont livrées, dont 99 %, 97 % et 83 % en moins d'une seconde ; le délai médian reste de 38 ms à 50 paquets/s, mais passe de 52 à 78 ms à 100 paquets/s et de 56 à 195 ms à 200 paquets/s. La livraison des données ordinaires est inchangée à l'intervalle de confiance près. Ces débits sont très supérieurs à la charge réaliste (2 paquets/s) : l'expérience démontre le mécanisme sous congestion, pas un gain en usage normal.


Variantes (paramètres de `WbanRouting`) : `noReplica` (la réplique ne prend jamais le relais), `secondarySink=false` avec `overhear=false` (pas de sink secondaire),
`thermalAware=false` (la température est ignorée par le routage et par l'alerte de niveau 0), `priorities=false` (files FIFO, réseau et MAC).

Métriques (`scripts/comparer.py`) : `livre` = mesures reçues / attendues sur toute la durée (la réplique compte pour son capteur) ;
`apres_panne` idem après t = 250 s ; `alertes` = alertes reçues ; `med`, `p95` = délai médian / 95e centile (ms) ;
`energie_J` ; `mT`, `mTmax`, `mTcap` = échauffement moyen, maximal (sink inclus) et maximal des capteurs, en millièmes de degré.

## Hypothèses (absentes de l'article, à lire avant d'interpréter les chiffres)
- Positions des nœuds relevées sur la figure 2 de l'article ; **affaiblissement radio estimé**, pas mesuré.
- 2 paquets/s par capteur, 505 s de simulation, panne à t = 250 s, 1 alerte tous les 10 paquets, capteurs critiques 2 et 11.
- Nœuds statiques ; associés au sink avant la simulation (`preConnected`, la connexion MAC de BNS se bloque avec 16 capteurs).
- Hello 1 s, attente d'ACK 0,2 s, 3 retransmissions. Puissance d'émission : capteurs et relais −20 dBm, sink −10 dBm.
- Radio toujours allumée : l'énergie distingue peu les protocoles. Mobilité non simulée.
- Seul IRAWP dispose du sink secondaire et des nœuds répliques.

## Ce qui est programmé dans IRAWP
Hello et table de voisins ; règle de prochain saut (distance en sauts, température, énergie) ; alerte de niveau 0 (batterie < 50 % ou
température > 37,00175 °C : alerte au sink, nœud inactif, réplique prend le relais), niveau 1 (plus court chemin évitant les nœuds chauds, sinon
voisin le moins chaud), niveau 2 (inondation) ; ACK du sink relayé ; 3 retransmissions puis alerte gardée et renvoyée chaque seconde ;
priorité des messages (réseau et file MAC) ; retour du paquet à l'expéditeur si bloqué ; signalement d'un voisin silencieux (10 périodes Hello, seulement si son lien était fiable auparavant) ;
reprise par le sink secondaire quand plus aucun nouveau numéro de Hello du sink n'est vu (direct ou relayé) pendant 3 périodes ; copie des données au sink secondaire par **écoute** (paramètre MAC `overhear`).

## Limites connues
- **L'actionneur n'est pas simulé** (hypothèse). Le retour à l'expéditeur ne se déclenche jamais dans les scénarios A–G.
- Sans panne, IRAWP et HEALTH sont proches ; dans le scénario D (sans panne), les mesures de 9 répétitions sur 10 sont identiques.
  IRAWP perd environ 1 point de livraison par rapport à HEALTH dans A.
- Signalement de voisin en panne (`scripts/rapports_voisins.py`) : juste quand un nœud tombe (B, E) ; sans panne, 0,1 faux rapport par simulation en A et B, 0 en D et E.
  Après une panne du sink (C, F), il reste environ 5 faux rapports par simulation (pertes de Hello autour de la reprise, cause non analysée en détail).
  Dans G, les rapports concernent le capteur 11 volontairement surchauffé : ils sont corrects, même si le script les compte comme « faux » (il ne connaît que les pannes `failAt`).
- Aucune reprise injustifiée du sink secondaire sur les 50 simulations sans panne du sink (A, B, D, E, G).
- Le sink secondaire garde une copie de 84 à 92 % des paquets reçus par le sink principal avant la panne (`scripts/copie_sink_secondaire.py`) ;
  les trames émises par un relais ne sont pas écoutées (plus nombreuses dans l'architecture 1).
- Le protocole inter-WBAN (IREWP) n'est pas simulé ici. PERA n'est pas comparé.

## Modifications de BNS (`patches/bns.patch`)
Limite de paquets (`ThroughputTest`) ; panne programmée (`ResourceManager.failAt`) ; mesures d'énergie et de température
(`TemperatureManager`) ; MAC `BaselineBANMac` : reprise par le sink secondaire (les numéros de séquence du nouveau hub continuent ceux de l'ancien, sinon les nœuds rejettent ses trames comme doublons), association préalable, priorité dans la file d'émission,
écoute, pas d'ACK sur les diffusions, identifiants MAC uniques ; correctif d'un plantage de LATOR (minuteur dans le passé).
`installer_bns.sh` retire en outre les dossiers `agent` et `manager` d'Antidote, inutiles ici.

## Crédits et licences
Castalia (NICTA) ; BNS et LATOR (MidiaCom, UFF) : https://github.com/midiacom/BNS-Framework — respecter leurs licences d'origine.
HEALTH : mémoire de master de Hachemane et Hadjkali (USTHB, 2022) et Oussane et al. ; réimplémenté ici d'après ces descriptions, pas d'après leur code.
