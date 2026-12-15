// Traffic generator + failure injection, identical for all compared protocols.
// Prints one line per packet sent (TX) and received (RX) for post-processing.
#include "FtApp.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

Define_Module(FtApp);

enum { SEND = 1, FAIL = 2 };

void FtApp::startup() {
    period = par("period"); failTime = par("failTime");
    alertEvery = par("alertEvery"); alertLevel = par("alertLevel"); replicaOf = par("replicaOf");
    sn = 0; active = replicaOf < 0;
    if (period > 0) setTimer(SEND, 5 + uniform(0, period));   // 5 s warm-up for discovery
    if (failTime >= 0) setTimer(FAIL, failTime);
}

void FtApp::timerFiredCallback(int index) {
    if (index == FAIL) { resMgrModule->destroyNode(); return; }
    if (active) {
        sn++;
        const char *type = (alertEvery > 0 && sn % alertEvery == 0) ? (alertLevel == 2 ? "A2" : "A1") : "BE";
        ApplicationPacket *p = createGenericDataPacket(0, sn);
        p->setName(type);
        printf("EV,TX,%d,%d,%s,%.6f\n", self, sn, type, simTime().dbl());
        toNetworkLayer(p, par("sinkAddress").stringValue());
    }
    setTimer(SEND, period);
}

void FtApp::fromNetworkLayer(ApplicationPacket *p, const char *source, double rssi, double lqi) {
    if (!strncmp(p->getName(), "ACT", 3)) {
        if (atoi(p->getName() + 3) == replicaOf && !active) {
            active = true;
            printf("EV,ACT,%d,%d,-,%.6f\n", self, replicaOf, simTime().dbl());
        }
        return;
    }
    printf("EV,RX,%d,%d,%s,%.6f,%d\n", atoi(source), p->getSequenceNumber(), p->getName(), (simTime() - p->getCreationTime()).dbl(), self);
}
