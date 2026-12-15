package node.application.ftApp;

simple FtApp like node.application.iApplication {
 parameters:
    string applicationID = default("ftApp");
    bool collectTraceInfo = default(false);
    int priority = default(1);
    int packetHeaderOverhead = default(8);
    int constantDataPayload = default(50);

    string sinkAddress = default("0");
    double period = default(1.0);       // s between two packets, 0 = silent
    int alertEvery = default(0);        // one alert every N packets, 0 = none
    int alertLevel = default(1);        // 1 or 2
    int replicaOf = default(-1);        // silent until the sink activates it
    double failTime = default(-1);      // s, -1 = no failure

 gates:
    output toCommunicationModule;
    output toSensorDeviceManager;
    input fromCommunicationModule;
    input fromSensorDeviceManager;
    input fromResourceManager;
}
