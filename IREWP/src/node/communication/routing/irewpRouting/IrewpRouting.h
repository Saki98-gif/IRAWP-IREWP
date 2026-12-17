#ifndef _IREWPROUTING_H_
#define _IREWPROUTING_H_
#include <map>
#include <set>
#include <list>
#include <string>
#include "VirtualRouting.h"
#include "IrewpPacket_m.h"
using namespace std;

enum IrType { IR_HELLO = 1, IR_DATA, IR_RREQ, IR_RREP, IR_RERR, IR_ACK };
enum IrTimer { IT_HELLO = 0, IT_RETRY = 1, IT_POWER = 2 };

struct IrNeighbor { double temp, energy, last; bool isAP; int hops; double stamp; double period; };
struct IrData { IrewpPacket *pkt; double sent; int tries; int via; double born; };

class IrewpRouting: public VirtualRouting {
    int numAPs, loss, maxRetries, pid, nextHop, rreqId;
    double helloPeriod, retryPeriod, w, tRef, tMax, e0, pNormal, pAlert;
    double lastRreq;
    map<int, IrNeighbor> nt;
    list<IrData> fa;                 // queue FA: alerts first
    map<int, int> reverseHop;        // origin of RREQ / data -> previous hop
    set<string> seen;
    set<int> excluded;               // neighbours that returned RERR

    bool isAccessPoint() { return self < numAPs; }
    double temperature() { return tempMgrModule->getSensorTemperature(); }
    int connectedAP();
    double ackTimeout;
    bool boostFirst, useCost, priority, retryOther, discovery;
    double rreqWait;              // route discovery back-off
    bool ackBE, adaptive, changed;
    int stable;
    double curPeriod;
    bool fresh(const IrNeighbor &);
    int routeNext(const string &path);
    int myDistance(double &stamp);
    map<int, int> misses;          // consecutive alerts not acknowledged, per neighbour
    int bestNeighbor(const string &path);
    IrewpPacket *make(int type);
    void tx(IrewpPacket *, int target, bool boosted = false);
    void discover(bool alert);
    void forward(IrData &);
    void flush();
    void enqueue(IrewpPacket *);
    void deliver(IrewpPacket *);
 protected:
    void startup();
    void finish();
    void fromApplicationLayer(cPacket *, const char *);
    void fromMacLayer(cPacket *, int, double, double);
    void timerFiredCallback(int);
};
#endif
