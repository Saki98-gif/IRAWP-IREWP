# IREWP: fault-tolerant inter-WBAN routing

Simulation code of the inter-WBAN protocol IREWP and of its comparison with AODV (the intra-WBAN protocol IRAWP is in the `IRAWP` folder of the same repository). Built with OMNeT++ 4.6 / Castalia, on top of the [BNS framework](https://github.com/midiacom/BNS-Framework).

| Folder | Content |
|---|---|
| `src/node/communication/routing/irewpRouting` | IREWP (inter-WBAN) |
| `src/node/application/ftApp` | traffic generator with alert messages |
| `patches/bns-changes.patch` | changes to BNS: failure injection, traces, AODV corrections |
| `Simulations/inter` | IREWP vs AODV under failures |

## Requirements
Linux (tested on Ubuntu 24.04), Python 3, matplotlib (figures), and:
- OMNeT++ 4.6 (tag `omnetpp-4.6`, commit `5fdad21`)
- [Antidote](https://github.com/conqlima/Antidote) (commit `34d6914`), built with `CFLAGS="-fcommon"` and installed

## Build
    ./setup.sh
    export LD_LIBRARY_PATH=<omnetpp-4.6>/lib:/usr/local/lib

## Reproduce the inter-WBAN results
    cd BNS-Framework/Castalia/Simulations/inter
    python3 fail.py 30 10 500    # nodes, runs, first seed
    python3 fail.py 60 10 500
    python3 fail.py 90 10 500
    # optional: same transmit power for IREWP alerts as for AODV
    PROTOS=aodv,irewp,irewp_eq python3 fail.py 60 10 500
    python3 figures.py

## Ablation study of IREWP
    cd BNS-Framework/Castalia/Simulations/inter
    PROTOS=irewp,irewp_nocost,irewp_nothermal,irewp_noprio,irewp_noalt,irewp_nodisc,irewp_noack python3 fail.py 60 10 500
The variants switch off, in turn: the cost function, the temperature term, the alert priority, the choice of another neighbour at
retransmission, the route discovery and the acknowledgement of best-effort messages (see parameters `useCost`, `w`/`tempMax`,
`priority`, `retryOther`, `discovery`, `ackBestEffort` of `IrewpRouting.ned`). Our results are in `Simulations/inter/ablation/`.

## Heterogeneous WBANs (effect of the cost function)
    cd BNS-Framework/Castalia/Simulations/inter
    PROTOS=irewp,irewp_nocost,irewp_nothermal,aodv python3 het.py 60 10 500
One WBAN in four has a weak battery (30 % of the initial energy), one in four is hot (SAR x20). The script reports the share of relayed
hops carried by weak and hot WBANs and the number of hot WBANs at the temperature limit. Our results: `Simulations/inter/ablation/het_N60_seed500.csv`.

## Simulation assumptions
- CSMA MAC (`TunableMAC`), not IEEE 802.15.6; static nodes.
- Inter-WBAN: 4 access points, random WBAN positions in 30 m x 30 m, 1 packet/s per WBAN, 1 in 4 is an alert, 100 s, 15 s transient failures (Poisson arrivals).

## Changes to the AODV baseline
Two crashes fixed; destination sequence number comparison fixed; each RREQ processed once; duplicate RREPs not relayed;
control messages given their RFC 3561 sizes; any access point accepted as destination; the destination (access point) also sends
Hello messages, so that AODV can detect its failure (RFC 3561, section 6.9).

## Known limitations
- IREWP alerts are sent at -10 dBm and AODV at -12 dBm; the `irewp_eq` variant uses -12 dBm for both.
- Static nodes only; mobility is not simulated. Inter-WBAN results use 10 runs per configuration (seeds 500 to 509).

## License
Castalia Academic Public License (non-commercial use), see `LICENSE`.

### Notes for Ubuntu 24.04
Build Antidote with:

    ./autogen.sh
    ./configure
    make CFLAGS="-g -O2 -fcommon -Wno-error"
    sudo make install && sudo ldconfig

`setup.sh` also needs the release libraries of OMNeT++. In the OMNeT++ directory:

    make MODE=release base

Before running the simulations:

    export LD_LIBRARY_PATH=<omnetpp-4.6>/lib:<omnetpp-4.6>/lib/gcc:/usr/local/lib
Figures of the paper: `python3 Simulations/inter/figures_article.py Simulations/inter figures`
