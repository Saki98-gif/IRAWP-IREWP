# Scenario H and controls (IRAWP, primary sink failure with Level 2 alerts)

* `pannes_irawp_H`   : as C (Deployment 1, primary sink fails at t = 250 s) but the critical sensors 2 and 11 (nodes 3 and 12 and their replicas 13, 14) send Level 2 alerts (broadcast), as in A.
* `pannes_irawp_H1`  : control, same sensors but Level 1 alerts (`criticalSensor = false`, single path).
* `pannes_irawp_Hnp` : H with priorities disabled (`priorities = false`), to separate the effect of the broadcast from that of the priority.

Run (10 runs each) from the BNS framework with the IRAWP code installed:

    SCEN="H Hnp H1" N=10 bash scripts/lancer.sh <Castalia> irawp
    python3 scripts/comparer_H.py <Castalia> H,Hnp,H1

Results of the 10 runs: `results/resultats_H.txt` (columns as in `resultats_pannes.txt`; `livre` = delivery ratio of the measurements).
