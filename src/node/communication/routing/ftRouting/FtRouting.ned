package node.communication.routing.ftRouting;

simple FtRouting like node.communication.routing.iRouting {
 parameters:
    bool collectTraceInfo = default(false);
    int maxNetFrameSize = default(0);
    int netDataFrameOverhead = default(10);
    int netBufferSize = default(64);

    string protocol = default("irawp");     // "irawp" or "health"
    int primarySink = default(0);
    int secondarySink = default(13);        // used by irawp only
    double helloPeriod = default(1.0);      // Delta T1 (s)
    double ackPeriod = default(0.5);        // s
    int maxRetries = default(5);
    double energyThreshold = default(0.5);  // alpha_E (fraction)
    double tempSoft = default(37.001);      // Tmax (health)
    double tempCritical = default(37.00175);// alpha_T

 gates:
    output toCommunicationModule;
    output toMacModule;
    input fromCommunicationModule;
    input fromMacModule;
    input fromCommModuleResourceMgr;
    input fromCommModuleTemperatureMgr;
}
