# IRAWP and IREWP: fault-tolerant routing for intra- and inter-WBAN communication

Simulation code, scripts and raw results accompanying the article on IRAWP (intra-WBAN) and IREWP (inter-WBAN).
Both are built on OMNeT++ 4.6 and the [BNS framework](https://github.com/midiacom/BNS-Framework) (Castalia).
The two protocols are evaluated separately; each folder is self-contained and has its own README with the installation and reproduction commands.

| Folder | Content | Article section |
|---|---|---|
| [`IRAWP/`](IRAWP) | intra-WBAN protocol IRAWP, compared with HEALTH and LATOR (scenarios A to G, ablation, priorities under load) | 6.1 |
| [`IREWP/`](IREWP) | inter-WBAN protocol IREWP, compared with AODV (failure types and rates, ablation, heterogeneous WBANs) | 6.2, 6.3 |

Both folders are tested on Ubuntu 24.04 with OMNeT++ 4.6 (tag `omnetpp-4.6`).
Simulation traces are not versioned (about 24 MB per run); they are regenerated when the simulations are run.

## License
Castalia Academic Public License (non-commercial use), see `IREWP/LICENSE`.
