#ifndef _FTAPP_H_
#define _FTAPP_H_
#include "VirtualApplication.h"
using namespace std;

class FtApp: public VirtualApplication {
    double period, failTime;
    int alertEvery, alertLevel, replicaOf, sn;
    bool active;
 protected:
    void startup();
    void fromNetworkLayer(ApplicationPacket *, const char *, double, double);
    void timerFiredCallback(int);
    void handleNetworkControlMessage(cMessage *) {}
};
#endif
