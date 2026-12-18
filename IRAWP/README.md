# Fault-Tolerant Routing for WBANs: IRAWP, HEALTH, and LATOR (OMNeT++ 4.6 / BNS-Framework)

Simulation code accompanying the paper on IRAWP, a fault-tolerant intra-WBAN routing protocol.

The code compares three protocols across two WBAN architectures, with and without failures (scenarios A–F in Table 1 of the paper), and evaluates Level-0 alerts (scenario G).

> This repository is a **complementary extension** of [BNS-Framework](https://github.com/midiacom/BNS-Framework) (based on Castalia):
> the BNS source code is not duplicated here. It is downloaded and modified using `patches/bns.patch`.

## Contents

| Directory | Description |
|---|---|
| `src/wbanRouting/` | Routing module developed for this study: IRAWP and HEALTH (`WbanRouting.cc/.h/.ned`, `WbanRoutingPacket.msg`). LATOR is provided by BNS. |
| `patches/bns.patch` | Modifications applied to BNS files (see below). |
| `simulations/` | Configurations: `pannes_<lator\|health\|irawp>_<A..F>`, `pannes_irawp_G`, the 17 ablation variants `abl_<variant>_<scenario>`, and the 12 traffic-load directories `charge_<prio\|noprio>_<rate>` (`omnetpp.ini`, `pathLossMap.txt`, `meta.json`). |
| `scripts/` | Installation, scenario generation, simulation execution, and metric calculation. |
| `results/` | `resultats_pannes.txt`: paper results (10 repetitions, mean ± 95% CI); `resultats_ablation.txt`: ablation study results; `resultats_charge.txt`: impact of priorities under increasing traffic load; `mesures/`: energy and temperature measurements for each repetition. |

## Reproducing the Results

Tested on Ubuntu 24.04 (Docker can also be used on macOS). Prerequisites: `g++ make bison flex git perl python3`.

```bash
bash scripts/installer_bns.sh                      # OMNeT++ 4.6 + BNS in ./wban (long: compilation)
bash scripts/reproduire.sh $PWD/wban/BNS-Framework/Castalia
```

Quick test (approximately 1 minute):

```bash
N=1 SCEN="A D" PROTOS="irawp health" SCEN_CMP=AD bash scripts/reproduire.sh ...
```

The complete experiment (3 protocols × 6 scenarios × 10 repetitions) takes several hours.

Scenario G (Level-0 alert):

```bash
SCEN=G bash scripts/lancer.sh <Castalia> irawp
```

Simulation traces (`Castalia-Trace.txt`, approximately 24 MB per simulation) are not version-controlled; they are regenerated at runtime.

`scripts/generer_scenarios.py` regenerates the `simulations/` directory. `scripts/ajuster_affaiblissement.py` provides the path-loss adjustment:

`PL(d) = 60.0 + 19.1·log10(d) dB`

used for the channel.

**Ablation study** (complete IRAWP versus a variant in which one mechanism is disabled at a time; scenarios B, C, E, F, and G for thermal mechanisms):

```bash
python3 scripts/generer_ablation.py <Castalia>     # creates simulations/abl_* from pannes_irawp_*
bash scripts/lancer_ablation.sh <Castalia>         # 17 directories × 10 repetitions, approximately 1 hour
python3 scripts/comparer_ablation.py <Castalia> BCEFG
python3 scripts/ablation_complements.py <Castalia> # alert delay and Level-0 alert (G)
```

**Message priorities under increasing traffic load** (IRAWP, Architecture 2, no failures; 5–20 packets/s: 105 s, 10 repetitions; 50–200 packets/s: 35 s, 5 repetitions; `noprio` = `priorities=false`):

```bash
python3 scripts/generer_charge.py <Castalia>
# Run each charge_* directory as for the other scenarios (lancer.sh), then:
python3 scripts/comparer_charge.py <Castalia> [rates]
```

Result: up to 20 packets/s, no measurable effect is observed (the queues do not fill up). At 50–200 packets/s (saturated network), the median alert delay remains approximately 50 ms with priorities, compared with 1.3–1.7 s without priorities, at the cost of a lower delivery ratio for ordinary data (approximately 6 percentage points at 50 packets/s). These rates are far higher than the realistic load (2 packets/s): the experiment demonstrates the mechanism, not a performance gain under normal operating conditions.

Variants ( `WbanRouting` parameters): `noReplica` (the replica never takes over), `secondarySink=false` with `overhear=false` (no secondary sink), `thermalAware=false` (temperature is ignored by routing and by Level-0 alerts), and `priorities=false` (FIFO queues at the network and MAC layers).

Metrics (`scripts/comparer.py`): `livre` = received / expected measurements over the entire simulation (measurements delivered by the replica count for its sensor); `apres_panne` = same metric after t = 250 s; `alertes` = received alerts; `med`, `p95` = median / 95th-percentile delay (ms); `energie_J`; `mT`, `mTmax`, `mTcap` = average temperature increase, maximum temperature increase (including the sink), and maximum sensor temperature increase, respectively, in thousandths of a degree.

## Assumptions (not specified in the paper; read before interpreting the results)

- Node positions were taken from Figure 2 of the paper; **radio path loss is estimated, not measured**.
- 2 packets/s per sensor, 505 s simulation duration, failure at t = 250 s, 1 alert every 10 packets, critical sensors 2 and 11.
- Static nodes; associated with the sink before the simulation (`preConnected`, because BNS MAC association gets stuck with 16 sensors).
- Hello interval: 1 s; ACK timeout: 0.2 s; 3 retransmissions. Transmission power: sensors and relays −20 dBm, sink −10 dBm.
- Radio always on: energy consumption does not significantly differentiate the protocols. Mobility is not simulated.
- Only IRAWP includes a secondary sink and replica nodes.

## IRAWP Implementation Details

Hello messages and neighbor table; next-hop selection rule (hop distance, temperature, energy); Level-0 alert (battery < 50% or temperature > 37.00175 °C: alert sent to the sink, node becomes inactive, replica takes over); Level-1 alert (shortest path avoiding hot nodes, otherwise the least-heated neighbor); Level-2 alert (flooding); relayed sink ACK; 3 retransmissions, after which the alert is retained and resent every second; message prioritization (network and MAC queue); packet returned to the sender if forwarding is blocked; silent-neighbor detection (10 Hello periods, only if its link was previously reliable); secondary sink takeover when no new sink Hello sequence number is received (directly or relayed) for 3 periods; data copied to the secondary sink through **overhearing** (MAC `overhear` parameter).

## Known Limitations

- **The actuator is not simulated** (assumption). The packet-return mechanism is never triggered in scenarios A–G.
- Without failures, IRAWP and HEALTH perform similarly. In scenario D (no failure), measurements are identical in 9 out of 10 repetitions. IRAWP has approximately a 1-percentage-point lower delivery ratio than HEALTH in scenario A.
- Neighbor-failure reporting (`scripts/rapports_voisins.py`): reports a failure when a node goes down (B, E); without failures, there are 0.1 false reports per simulation in A and B, and none in D and E. After a sink failure (C, F), approximately 5 false reports per simulation remain (Hello losses around the takeover; the cause has not been analyzed in detail). In G, reports concern sensor 11, which is deliberately overheated: these reports are correct, although the script counts them as "false" (it only knows about `failAt` failures).
- No unjustified secondary sink takeover occurred in the 50 simulations without sink failure (A, B, D, E, G).
- The secondary sink retains a copy of 84–92% of the packets received by the primary sink before the failure (`scripts/copie_sink_secondaire.py`); frames transmitted by a relay are not overheard (they are more numerous in Architecture 1).
- The inter-WBAN protocol (IREWP) is not simulated here. PERA is not compared.

## BNS Modifications (`patches/bns.patch`)

Packet-count limit (`ThroughputTest`); programmed failure (`ResourceManager.failAt`); energy and temperature measurements (`TemperatureManager`); `BaselineBANMac` modifications: secondary sink takeover (the new hub's sequence numbers continue from those of the old one; otherwise, nodes reject its frames as duplicates), prior association, transmission-queue prioritization, overhearing, no ACK for broadcasts, unique MAC identifiers; fix for an LATOR crash (timer scheduled in the past).

`installer_bns.sh` also removes the `agent` and `manager` directories from Antidote, which are not needed here.

## Credits and Licenses

Castalia (NICTA); BNS and LATOR (MidiaCom, UFF): https://github.com/midiacom/BNS-Framework — their original licenses must be respected.

HEALTH: based on the master's thesis by Hachemane and Hadjkali (USTHB, 2022) and Oussane et al.; reimplemented here based on these descriptions, not on their source code.
