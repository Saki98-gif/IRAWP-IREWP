// Re-implementation of HEALTH (thesis, algorithms III.3-III.17) and IRAWP (article, section 4)
#include "FtRouting.h"
#include <cstdio>
#include <sstream>

Define_Module(FtRouting);

static string tag(int i) { ostringstream s; s << "," << i << ","; return s.str(); }
static bool visited(FtPacket *p, int i) { return string(p->getPath()).find(tag(i)) != string::npos; }

void FtRouting::startup() {
    irawp = string(par("protocol").stringValue()) == "irawp";
    primary = par("primarySink"); secondary = par("secondarySink");
    helloPeriod = par("helloPeriod"); ackPeriod = par("ackPeriod"); maxRetries = par("maxRetries");
    eTh = par("energyThreshold"); tSoft = par("tempSoft"); tCrit = par("tempCritical");
    route = -1; pid = 0; myHops = 1000; mySinkSeq = 0; level0Sent = 0; lastPrimary = 0;
    setTimer(T_HELLO, uniform(0, 0.5));
    setTimer(T_ACK, ackPeriod);
    setTimer(T_PENDING, helloPeriod);
}

void FtRouting::finish() {
    for (list<FtPacket*>::iterator i = pending.begin(); i != pending.end(); ++i) cancelAndDelete(*i);
    for (map<int,Unacked>::iterator i = unacked.begin(); i != unacked.end(); ++i) cancelAndDelete(i->second.pkt);
    pending.clear(); unacked.clear();
    VirtualRouting::finish();
}

FtPacket *FtRouting::make(int type, int target) {
    FtPacket *p = new FtPacket("FT", NETWORK_LAYER_PACKET);
    p->setType(type); p->setOrigin(self); p->setTarget(target); p->setPid(++pid);
    p->setHops(0); p->setSinkSeq(mySinkSeq); p->setPath("");
    p->setByteLength(16);
    p->setSource(SELF_NETWORK_ADDRESS);
    return p;
}

void FtRouting::tx(FtPacket *p, int target) {
    p->setTarget(target);
    if (target < 0) toMacLayer(p, BROADCAST_MAC_ADDRESS);
    else toMacLayer(p, target);
}

// remove silent neighbours (3 periods) and recompute the distance to the active sink
void FtRouting::refresh() {
    double now = simTime().dbl();
    for (map<int,Neighbor>::iterator i = nt.begin(); i != nt.end(); ) {
        if (now - i->second.last > 3 * helloPeriod) {
            int dead = i->first;
            nt.erase(i++);
            if (route == dead) route = -1;
            if (irawp) {   // report the failure; a sink that sees it wakes the replica itself
                FtPacket *f = make(actingSink() ? FT_ACTIVATE : FT_FAIL, -1); f->setHops(dead); tx(f, -1);
            }
        } else ++i;
    }
    if (actingSink()) { myHops = 0; return; }
    int bestSeq = 0, best = 1000;
    for (map<int,Neighbor>::iterator i = nt.begin(); i != nt.end(); ++i)
        if (i->second.sinkSeq > bestSeq) bestSeq = i->second.sinkSeq;
    for (map<int,Neighbor>::iterator i = nt.begin(); i != nt.end(); ++i)
        if (i->second.sinkSeq >= bestSeq - 1 && i->second.hops + 1 < best) best = i->second.hops + 1;
    myHops = best; mySinkSeq = bestSeq;
}

void FtRouting::sendHello() {
    refresh();
    if (actingSink()) mySinkSeq++;
    FtPacket *p = make(FT_HELLO, -1);
    p->setHops(myHops); p->setSinkSeq(mySinkSeq);
    p->setTemp(temperature()); p->setEnergy(energyLeft());
    tx(p, -1);
}

// HEALTH: E/T cost. IRAWP: closer to the sink, not overheated, coolest first.
bool FtRouting::routeBestEffort(FtPacket *p) {
    int best = -1, backup = -1;
    double bestScore = -1e18, backupE = -1;
    for (map<int,Neighbor>::iterator i = nt.begin(); i != nt.end(); ++i) {
        int k = i->first; Neighbor &n = i->second;
        if (n.hops == 0) { best = k; break; }
        if (visited(p, k)) continue;
        if (irawp) {
            if (n.temp < tCrit && n.hops < myHops && -n.temp > bestScore) { best = k; bestScore = -n.temp; }
            else if (n.temp < tCrit && n.hops == myHops && n.energy > backupE) { backup = k; backupE = n.energy; }
        } else {
            if (n.energy > eTh && n.temp < tSoft) {
                if (n.energy / n.temp > bestScore) { best = k; bestScore = n.energy / n.temp; }
            } else if (n.temp < tCrit && n.energy > backupE) { backup = k; backupE = n.energy; }
        }
    }
    int next = best >= 0 ? best : backup;
    if (next < 0) return false;
    p->setPath((string(p->getPath()) + tag(self)).c_str());
    tx(p, next);
    return true;
}

// critical alerts use a larger transmission range
void FtRouting::boost(FtPacket *p, int target) {
    toMacLayer(createRadioCommand(SET_TX_OUTPUT, -10.0));
    tx(p, target);
    setTimer(T_POWER, 0.02);     // restore only after the MAC has sent the packet
}

bool FtRouting::routeAlert(FtPacket *p) {
    int type = p->getType();
    if (type == FT_CRIT) {
        if (irawp) { boost(p, -1); return true; }              // level 2: flooding
        int sink = nt.count(primary) ? primary : -1;           // HEALTH: two hops at most
        boost(p, sink);
        return true;
    }
    // type FT_A1
    if (!irawp) {                                              // HEALTH: on-demand route
        if (nt.count(primary)) { tx(p, primary); return true; }
        if (route >= 0 && nt.count(route)) { tx(p, route); return true; }
        FtPacket *q = make(FT_RREQ, -1);
        seen.insert(string("q") + tag(self) + tag(q->getPid()));
        tx(q, -1);
        return false;
    }
    int best = -1, coolest = -1; double bestHops = 1e9, coolT = 1e9;
    for (map<int,Neighbor>::iterator i = nt.begin(); i != nt.end(); ++i) {
        int k = i->first; Neighbor &n = i->second;
        if (n.hops == 0) { best = k; break; }
        if (visited(p, k)) continue;
        if (n.temp < tCrit && n.hops < bestHops) { best = k; bestHops = n.hops; }
        if (n.temp < coolT) { coolest = k; coolT = n.temp; }
    }
    int next = best >= 0 ? best : coolest;
    if (next < 0) return false;
    p->setPath((string(p->getPath()) + tag(self)).c_str());
    tx(p, next);
    return true;
}

bool FtRouting::route_(FtPacket *p) {
    return p->getType() == FT_BE ? routeBestEffort(p) : routeAlert(p);
}

void FtRouting::hold(FtPacket *p) {
    if ((int)pending.size() >= netBufferSize) { delete pending.front(); pending.pop_front(); }
    pending.push_back(p);
}

void FtRouting::fromApplicationLayer(cPacket *pkt, const char *destination) {
    string name = pkt->getName();
    int type = name == "A2" ? FT_CRIT : (name == "A1" ? FT_A1 : FT_BE);
    FtPacket *p = make(type, -1);
    p->setByteLength(netDataFrameOverhead);
    encapsulatePacket(p, pkt);
    if (actingSink()) { deliver(p); delete p; return; }
    if (type != FT_BE) {                                       // keep a copy until ACK
        Unacked u = { p->dup(), 0, simTime().dbl() };
        unacked[p->getPid()] = u;
    }
    FtPacket *copy = p->dup();
    if (route_(p)) delete copy;
    else { delete p; hold(copy); }
}

void FtRouting::deliver(FtPacket *p) {
    ostringstream key; key << "d" << p->getOrigin() << ":" << p->getPid();
    if (!seen.insert(key.str()).second) return;
    cPacket *copy = p->dup();
    toApplicationLayer(decapsulatePacket(copy));
}

void FtRouting::ack(FtPacket *p, int to) {
    FtPacket *a = make(FT_ACK, to);
    a->setOrigin(p->getOrigin()); a->setPid(p->getPid());
    if (p->getType() == FT_CRIT) boost(a, -1); else tx(a, -1);
}

void FtRouting::fromMacLayer(cPacket *pkt, int src, double rssi, double lqi) {
    FtPacket *p = dynamic_cast<FtPacket*>(pkt);
    if (!p) return;
    int type = p->getType(), origin = p->getOrigin(), target = p->getTarget();
    if (target >= 0 && target != self) return;
    ostringstream key; key << type << ":" << origin << ":" << p->getPid();

    switch (type) {
    case FT_HELLO: {
        Neighbor n = { p->getTemp(), p->getEnergy(), simTime().dbl(), p->getHops(), p->getSinkSeq() };
        nt[src] = n;
        if (src == primary) lastPrimary = simTime().dbl();
        break;
    }
    case FT_ACK:
        if (origin == self) {
            map<int,Unacked>::iterator u = unacked.find(p->getPid());
            if (u != unacked.end()) { cancelAndDelete(u->second.pkt); unacked.erase(u); }
        } else if (seen.insert(key.str()).second) tx(p->dup(), -1);
        break;
    case FT_FAIL:
    case FT_ACTIVATE:
        if (!seen.insert(key.str()).second) break;
        if (type == FT_FAIL && actingSink()) {                 // sink wakes the replica
            FtPacket *a = make(FT_ACTIVATE, -1); a->setHops(p->getHops()); tx(a, -1);
        } else {
            if (type == FT_ACTIVATE) {
                ostringstream s; s << "ACT" << p->getHops();
                ApplicationPacket *w = new ApplicationPacket(s.str().c_str(), APPLICATION_PACKET);
                w->setApplicationID("ftApp");
                toApplicationLayer(w);
            }
            tx(p->dup(), -1);
        }
        break;
    case FT_RREQ:
        if (temperature() >= tCrit) break;
        if (origin == self || !seen.insert(string("q") + tag(origin) + tag(p->getPid())).second) break;
        reverseHop[origin] = src;
        if (actingSink() || nt.count(primary) || (route >= 0 && nt.count(route))) {
            FtPacket *r = make(FT_RREP, src); r->setOrigin(origin); tx(r, src);
        } else tx(p->dup(), -1);
        break;
    case FT_RREP:
        route = src;
        if (origin != self && reverseHop.count(origin)) tx(p->dup(), reverseHop[origin]);
        else for (list<FtPacket*>::iterator i = pending.begin(); i != pending.end(); ) {
            if ((*i)->getType() == FT_A1) { tx(*i, src); i = pending.erase(i); } else ++i;
        }
        break;
    case FT_BE:
    case FT_A1:
    case FT_CRIT: {
        if (actingSink()) { deliver(p); if (type != FT_BE) ack(p, src); break; }
        if (type == FT_CRIT) {
            if (!seen.insert(key.str()).second) break;
            if (irawp || nt.count(primary)) {
                if (!irawp) ack(p, src);
                boost(p->dup(), irawp ? -1 : primary);
            }
            break;
        }
        FtPacket *f = p->dup();
        if (!route_(f)) {
            if (type == FT_BE && target == self) { delete f; FtPacket *b = p->dup(); b->setPath((string(b->getPath()) + tag(self)).c_str()); tx(b, src); }
            else hold(f);
        }
        break;
    }
    }
}

void FtRouting::timerFiredCallback(int index) {
    if (index == T_POWER) {
        toMacLayer(createRadioCommand(SET_TX_OUTPUT, -15.0));
    } else if (index == T_HELLO) {
        sendHello();
        if (irawp && !level0Sent && (energyLeft() < eTh || temperature() > tCrit) && !actingSink()) {
            FtPacket *f = make(FT_FAIL, -1); f->setHops(self); tx(f, -1); level0Sent = 1;
        }
        setTimer(T_HELLO, helloPeriod + uniform(0, 0.02));
    } else if (index == T_ACK) {
        for (map<int,Unacked>::iterator u = unacked.begin(); u != unacked.end(); ) {
            if (u->second.tries >= maxRetries) { cancelAndDelete(u->second.pkt); unacked.erase(u++); continue; }
            if (simTime().dbl() - u->second.sent >= ackPeriod) {
                u->second.tries++;
                FtPacket *c = u->second.pkt->dup();
                if (!route_(c)) delete c;
            }
            ++u;
        }
        setTimer(T_ACK, ackPeriod);
    } else {
        for (int n = pending.size(); n > 0; n--) {
            FtPacket *p = pending.front(); pending.pop_front();
            FtPacket *c = p->dup();
            if (route_(c)) delete p; else { delete c; pending.push_back(p); }
        }
        setTimer(T_PENDING, helloPeriod);
    }
}
