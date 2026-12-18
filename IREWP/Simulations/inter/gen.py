# 4 access points (ids 0-3) + N WBANs placed at random in 30 x 30 m. Both protocols may use any AP.
import random, os
def ini(proto, n, rep):
    rng = random.Random(1000 * n + rep)
    aps = [(7.5, 7.5), (22.5, 7.5), (7.5, 22.5), (22.5, 22.5)]
    pos = aps + [(rng.uniform(0, 30), rng.uniform(0, 30)) for _ in range(n)]
    s = f"""[General]
include ../Parameters/Castalia.ini
sim-time-limit = 100s
SN.field_x = 30
SN.field_y = 30
SN.numNodes = {len(pos)}
SN.node[*].Communication.Radio.RadioParametersFile = "../Parameters/Radio/BANRadio.txt"
SN.node[*].Communication.Radio.TxOutputPower = "-12dBm"
SN.node[*].Communication.MACProtocolName = "TunableMAC"
SN.node[*].TemperatureManager.folderPath = "."
SN.node[*].TemperatureManager.riseTemperatureLimit = 0.00175
SN.node[*].ApplicationName = "node.application.ftApp.FtApp"
SN.node[0..3].Application.period = 0
SN.node[*].Application.period = 1.0
SN.node[*].Application.alertEvery = 4
"""
    if proto.startswith("irewp"):
        ABL = {"irewp_nocost": ["useCost = false"], "irewp_nothermal": ["w = 0", "tempMax = 1000"], "irewp_noprio": ["priority = false"],
               "irewp_noalt": ["retryOther = false"], "irewp_nodisc": ["discovery = false"], "irewp_noack": ["ackBestEffort = false"]}
        for p_ in ABL.get(proto, []): s += "SN.node[*].Communication.Routing." + p_ + "\n"
        if proto == "irewp_eq": s += "SN.node[*].Communication.Routing.alertPower = -12\n"
        s += 'SN.node[*].Communication.RoutingProtocolName = "node.communication.routing.irewpRouting.IrewpRouting"\n'
    else:
        s += """SN.node[*].Communication.RoutingProtocolName = "AodvRouting"
SN.node[*].Communication.Routing.helloInterval = 1000
SN.node[*].Communication.Routing.allowedHelloLoss = 3
SN.node[*].Communication.Routing.nodeTraversalTime = 40
SN.node[*].Communication.Routing.activeRouteTimeout = 3000
SN.node[*].Communication.Routing.netBufferSize = 64
"""
    for i, (x, y) in enumerate(pos):
        s += f"SN.node[{i}].xCoor = {x:.2f}\nSN.node[{i}].yCoor = {y:.2f}\n"
        if i >= 4:
            ap = min(range(4), key=lambda a: (aps[a][0] - x) ** 2 + (aps[a][1] - y) ** 2)
            s += f'SN.node[{i}].Application.sinkAddress = "0"\n'
            if os.environ.get("HET") == "1":      # heterogeneous WBANs: weak batteries (1 in 4) and hot WBANs (1 in 4)
                if i % 4 == 0: s += f"SN.node[{i}].ResourceManager.initialEnergy = {0.3 * 18720}\n"
                if i % 4 == 1: s += f"SN.node[{i}].TemperatureManager.SAR = {float(os.environ.get('HOTSAR', 20)) * 0.8402}\n"
    return s
