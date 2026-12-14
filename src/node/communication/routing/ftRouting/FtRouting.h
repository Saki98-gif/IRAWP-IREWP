#ifndef _FTROUTING_H_
#define _FTROUTING_H_
#include <map>
#include <set>
#include <string>
#include "VirtualRouting.h"
#include "FtPacket_m.h"
using namespace std;

enum FtType { FT_HELLO=1, FT_BE, FT_A1, FT_CRIT, FT_ACK, FT_RREQ, FT_RREP, FT_RERR, FT_FAIL, FT_ACTIVATE };
enum FtTimer { T_HELLO=0, T_ACK=1, T_PENDING=2, T_POWER=3 };

struct Neighbor { double temp, energy, last; int hops, sinkSeq; };
struct Unacked { FtPacket *pkt; int tries; double sent; };

class FtRouting: public VirtualRouting {
    bool irawp;
    int primary, secondary, maxRetries;
    double helloPeriod, ackPeriod, eTh, tSoft, tCrit;

    map<int, Neighbor> nt;
    set<string> seen;
    map<int, Unacked> unacked;
    list<FtPacket*> pending;
    map<int,int> reverseHop;    // RREQ origin -> previous hop
    int route;                  // health: next hop found by RREQ/RREP
    int pid, myHops, mySinkSeq, level0Sent;
    double lastPrimary;

    double temperature() { return tempMgrModule->getSensorTemperature(); }
    double energyLeft() { return resMgrModule->getRemainingEnergy() / 18720.0; }
    bool actingSink() { return self == primary || (irawp && self == secondary && simTime().dbl() - lastPrimary > 3 * helloPeriod); }

    FtPacket *make(int type, int target);
    void tx(FtPacket *, int target);
    void sendHello();
    void refresh();
    bool route_(FtPacket *);
    bool routeBestEffort(FtPacket *);
    bool routeAlert(FtPacket *);
    void boost(FtPacket *, int target);
    void deliver(FtPacket *);
    void ack(FtPacket *, int to);
    void hold(FtPacket *);
 protected:
    void startup();
    void finish();
    void fromApplicationLayer(cPacket *, const char *);
    void fromMacLayer(cPacket *, int, double, double);
    void timerFiredCallback(int);
};
#endif
