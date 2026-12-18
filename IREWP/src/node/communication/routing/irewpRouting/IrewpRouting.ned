package node.communication.routing.irewpRouting;

simple IrewpRouting like node.communication.routing.iRouting {
 parameters:
    bool collectTraceInfo = default(false);
    int maxNetFrameSize = default(0);
    int netDataFrameOverhead = default(10);
    int netBufferSize = default(64);

    bool ackBestEffort = default(true);     // false: only alerts are acknowledged
    bool adaptiveHello = default(false);     // true: Hello period doubles while the neighbourhood is stable
    double ackTimeout = default(0.03);      // first retransmission timer (s)
    bool useCost = default(true);            // ablation: false = next hop chosen by hop count only
    bool priority = default(true);           // ablation: false = alerts treated like best-effort messages
    bool retryOther = default(true);         // ablation: false = retransmissions always use the same neighbour
    bool discovery = default(true);          // ablation: false = no RREQ / RREP route discovery
    bool boostFirstTry = default(true);     // false: larger range only for retransmissions and discovery
    int numAPs = default(4);                 // nodes 0..numAPs-1 are access points
    double helloPeriod = default(1.0);       // s
    int allowedHelloLoss = default(3);
    double retryPeriod = default(0.5);       // RREP / ACK timer, s
    int maxRetries = default(5);
    double w = default(1.0);
    double tempRef = default(37.0);
    double tempMax = default(37.00175);      // alpha_T
    double initialEnergy = default(18720);
    double normalPower = default(-12);       // dBm
    double alertPower = default(-10);        // dBm

 gates:
    output toCommunicationModule;
    output toMacModule;
    input fromCommunicationModule;
    input fromMacModule;
    input fromCommModuleResourceMgr;
    input fromCommModuleTemperatureMgr;
}
