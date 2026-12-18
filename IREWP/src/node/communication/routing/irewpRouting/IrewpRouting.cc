// IREWP (inter-WBAN), from section 5 of the article, with cost C_j = 1/E_j + w (T_j - Tref)/(Tmax - Tref)
#include "IrewpRouting.h"
#include <sstream>
#include <cstdio>
#include <algorithm>

Define_Module(IrewpRouting);

static string tag(int i) { ostringstream s; s << "," << i << ","; return s.str(); }

void IrewpRouting::startup() {
    numAPs = par("numAPs"); helloPeriod = par("helloPeriod"); loss = par("allowedHelloLoss");
    retryPeriod = par("retryPeriod"); maxRetries = par("maxRetries"); w = par("w");
    tRef = par("tempRef"); tMax = par("tempMax"); e0 = par("initialEnergy");
    pNormal = par("normalPower"); pAlert = par("alertPower");
    ackBE = par("ackBestEffort"); adaptive = par("adaptiveHello"); changed = false; stable = 0; curPeriod = helloPeriod;
    ackTimeout = par("ackTimeout"); boostFirst = par("boostFirstTry"); useCost = par("useCost"); priority = par("priority"); retryOther = par("retryOther"); discovery = par("discovery");
    rreqWait = 0.5;
    pid = 0; rreqId = 0; nextHop = -1; lastRreq = -1;
    setTimer(IT_HELLO, uniform(0, helloPeriod));
    setTimer(IT_RETRY, retryPeriod);
}

void IrewpRouting::finish() {
    if (!isAccessPoint()) printf("EV,ST,%d,%.8f,%.5f\n", self, temperature(), resMgrModule->getRemainingEnergy() / e0);
    for (list<IrData>::iterator i = fa.begin(); i != fa.end(); ++i) cancelAndDelete(i->pkt);
    fa.clear();
    VirtualRouting::finish();
}

IrewpPacket *IrewpRouting::make(int type) {
    IrewpPacket *p = new IrewpPacket("IREWP", NETWORK_LAYER_PACKET);
    p->setType(type); p->setOrigin(self); p->setPid(++pid); p->setPath(""); p->setAlert(false);
    p->setIsAP(isAccessPoint()); p->setByteLength(16); p->setSource(SELF_NETWORK_ADDRESS);
    return p;
}

void IrewpRouting::tx(IrewpPacket *p, int target, bool boosted) {
    static const char *names[] = {"", "HELLO", "DATA", "RREQ", "RREP", "RERR", "ACK"};
    p->setName(names[p->getType()]);
    p->setTarget(target);
    if (boosted && priority) {       // increased transmission radius, restored after sending
        toMacLayer(createRadioCommand(SET_TX_OUTPUT, pAlert));
        setTimer(IT_POWER, 0.02);
    }
    if (target < 0) toMacLayer(p, BROADCAST_MAC_ADDRESS);
    else toMacLayer(p, target);
}

int IrewpRouting::connectedAP() {
    for (map<int,IrNeighbor>::iterator i = nt.begin(); i != nt.end(); ++i)
        if (i->second.isAP) return i->first;
    return -1;
}

int IrewpRouting::bestNeighbor(const string &path) {
    int best = -1;
    double cmin = 1e18;
    for (map<int,IrNeighbor>::iterator i = nt.begin(); i != nt.end(); ++i) {
        IrNeighbor &n = i->second;
        if (excluded.count(i->first) || path.find(tag(i->first)) != string::npos) continue;
        if (n.temp >= tMax || n.energy <= 0) continue;
        double c = useCost ? 1.0 / n.energy + w * (n.temp - tRef) / (tMax - tRef) : 0;
        if (c < cmin) { cmin = c; best = i->first; }
    }
    return best;
}

// Hop Count field of the routing table: information expires if the access point stops refreshing it
bool IrewpRouting::fresh(const IrNeighbor &n) {
    return n.hops < 15 && simTime().dbl() - n.stamp <= (loss + n.hops) * (adaptive ? 2 * helloPeriod : helloPeriod);
}

int IrewpRouting::myDistance(double &stamp) {
    int best = 99;
    stamp = 0;
    for (map<int,IrNeighbor>::iterator i = nt.begin(); i != nt.end(); ++i) {
        IrNeighbor &n = i->second;
        if (!fresh(n)) continue;
        if (n.hops + 1 < best || (n.hops + 1 == best && n.stamp > stamp)) { best = n.hops + 1; stamp = n.stamp; }
    }
    return best;
}

// fewest hops to an access point first, then the lowest cost C_j
int IrewpRouting::routeNext(const string &path) {
    int best = -1, hmin = 99;
    double cmin = 1e18;
    for (map<int,IrNeighbor>::iterator i = nt.begin(); i != nt.end(); ++i) {
        IrNeighbor &n = i->second;
        if (!fresh(n) || path.find(tag(i->first)) != string::npos) continue;
        if (!n.isAP && (n.temp >= tMax || n.energy <= 0)) continue;
        double c = (n.isAP || !useCost) ? 0 : 1.0 / n.energy + w * (n.temp - tRef) / (tMax - tRef);
        if (n.hops < hmin || (n.hops == hmin && c < cmin)) { hmin = n.hops; cmin = c; best = i->first; }
    }
    return best;
}

// route discovery: unicast to the lowest-cost neighbour (best effort), broadcast (alert)
void IrewpRouting::discover(bool alert) {
    if (!discovery || (lastRreq >= 0 && simTime().dbl() - lastRreq < rreqWait)) return;
    IrewpPacket *q = make(IR_RREQ);
    q->setAlert(alert); q->setPath(tag(self).c_str()); q->setPid(++rreqId);
    int target = -1;
    if (!alert) {
        target = bestNeighbor(q->getPath());
        if (target < 0) { delete q; excluded.clear(); return; }
    }
    lastRreq = simTime().dbl();
    rreqWait = rreqWait * 2 > 8 ? 8 : rreqWait * 2;
    tx(q, target, alert);
}

void IrewpRouting::forward(IrData &d) {
    int next = -1;
    if (d.via >= 0 && retryOther) next = routeNext(string(d.pkt->getPath()) + tag(d.via));   // retry: try another neighbour first
    if (next < 0) next = routeNext(d.pkt->getPath());
    if (next < 0) next = nextHop;                         // route obtained by RREQ / RREP
    if (next < 0) { discover(d.pkt->getAlert()); return; }
    tx(d.pkt->dup(), next, d.pkt->getAlert() && (boostFirst || d.tries > 0));
    d.via = next;
    d.sent = simTime().dbl();
    d.tries++;
}

// every packet stays in FA until the next hop acknowledges it
void IrewpRouting::flush() {
    for (list<IrData>::iterator i = fa.begin(); i != fa.end(); ++i)
        if (i->tries == 0) forward(*i);
    if (!ackBE)
        for (list<IrData>::iterator i = fa.begin(); i != fa.end(); )
            if (!i->pkt->getAlert() && i->tries > 0) { delete i->pkt; i = fa.erase(i); } else ++i;
}

void IrewpRouting::enqueue(IrewpPacket *p) {
    IrData d = { p, 0, 0, -1, simTime().dbl() };
    list<IrData>::iterator pos = fa.end();
    if (p->getAlert() && priority) { pos = fa.begin(); while (pos != fa.end() && pos->pkt->getAlert()) ++pos; }
    fa.insert(pos, d);
    if ((int)fa.size() > netBufferSize) { delete fa.back().pkt; fa.pop_back(); }
    flush();
}

void IrewpRouting::fromApplicationLayer(cPacket *pkt, const char *) {
    IrewpPacket *p = make(IR_DATA);
    p->setAlert(pkt->getName()[0] == 'A');
    p->setByteLength(netDataFrameOverhead);
    encapsulatePacket(p, pkt);
    p->setPath(tag(self).c_str());
    enqueue(p);
}

void IrewpRouting::deliver(IrewpPacket *p) {
    ostringstream key; key << "d" << p->getOrigin() << ":" << p->getPid();
    if (!seen.insert(key.str()).second) return;
    IrewpPacket *copy = p->dup();
    toApplicationLayer(decapsulatePacket(copy));
}

void IrewpRouting::fromMacLayer(cPacket *pkt, int src, double, double) {
    IrewpPacket *p = dynamic_cast<IrewpPacket*>(pkt);
    if (!p) return;
    int type = p->getType(), origin = p->getOrigin(), target = p->getTarget();
    if (target >= 0 && target != self) return;

    if (type == IR_HELLO) {
        if (isAccessPoint()) return;
        IrNeighbor n = { p->getTemp(), p->getEnergy(), simTime().dbl(), p->getIsAP(), p->getHopsToAP(), p->getStamp(), p->getPeriod() };
        if (!nt.count(src)) changed = true;
        nt[src] = n;
        misses[src] = 0;
        return;
    }
    if (type == IR_DATA) {
        if (p->getAlert() || ackBE) {                 // hop-by-hop acknowledgement
            IrewpPacket *a = make(IR_ACK); a->setOrigin(origin); a->setPid(p->getPid()); tx(a, src, p->getAlert() && boostFirst);
        }
        if (isAccessPoint()) { deliver(p); return; }
        ostringstream key; key << "f" << origin << ":" << p->getPid();
        reverseHop[origin] = src;
        if (!seen.insert(key.str()).second) return;       // retransmission already held
        if (string(p->getPath()).find(tag(self)) != string::npos) return;   // loop
        IrewpPacket *f = p->dup();
        f->setPath((string(p->getPath()) + tag(self)).c_str());
        enqueue(f);
        return;
    }
    if (type == IR_RREQ) {
        reverseHop[origin] = src;
        ostringstream key; key << "q" << origin << ":" << p->getPid();
        if (isAccessPoint() || connectedAP() >= 0) {     // connected node: immediate RREP
            ostringstream done; done << "a" << origin << ":" << p->getPid();
            if (!seen.insert(done.str()).second) return;
            IrewpPacket *r = make(IR_RREP); r->setOrigin(origin); r->setAlert(p->getAlert()); r->setPid(p->getPid());
            tx(r, src, p->getAlert());
            return;
        }
        if (!seen.insert(key.str()).second || string(p->getPath()).find(tag(self)) != string::npos) return;
        IrewpPacket *f = p->dup();
        f->setPath((string(p->getPath()) + tag(self)).c_str());
        if (p->getAlert()) { tx(f, -1, true); return; }
        int next = bestNeighbor(f->getPath());
        if (next >= 0) tx(f, next);
        else { delete f; IrewpPacket *e = make(IR_RERR); e->setOrigin(origin); tx(e, src); }
        return;
    }
    if (type == IR_RREP) {
        rreqWait = 0.5;
        if (nextHop < 0 || !nt.count(nextHop)) nextHop = src;
        ostringstream done; done << "p" << origin << ":" << p->getPid();
        if (origin != self && reverseHop.count(origin) && reverseHop[origin] != src && seen.insert(done.str()).second) {
            IrewpPacket *r = p->dup(); tx(r, reverseHop[origin], p->getAlert());
        }
        flush();
        return;
    }
    if (type == IR_RERR) {
        excluded.insert(src);
        if (nextHop == src) nextHop = -1;
        if (origin != self && reverseHop.count(origin)) { IrewpPacket *e = p->dup(); tx(e, reverseHop[origin]); }
        return;
    }
    if (type == IR_ACK) {
        misses[src] = 0;
        for (list<IrData>::iterator i = fa.begin(); i != fa.end(); ++i)
            if (i->pkt->getOrigin() == origin && i->pkt->getPid() == p->getPid()) {
                delete i->pkt; fa.erase(i); break;
            }
    }
}

void IrewpRouting::timerFiredCallback(int index) {
    double now = simTime().dbl();
    if (index == IT_POWER) {
        toMacLayer(createRadioCommand(SET_TX_OUTPUT, pNormal));
    } else if (index == IT_HELLO) {
        for (map<int,IrNeighbor>::iterator i = nt.begin(); i != nt.end(); ) {
            if (now - i->second.last > loss * i->second.period) {       // failure detected
                printf("EV,DET,%d,%d,%.6f\n", self, i->first, now);
                if (i->first == nextHop) nextHop = -1;
                nt.erase(i++);
                changed = true;
            } else ++i;
        }
        excluded.clear();
        stable = changed ? 0 : stable + 1;
        changed = false;
        curPeriod = (adaptive && stable >= 5) ? 2 * helloPeriod : helloPeriod;
        IrewpPacket *h = make(IR_HELLO);
        h->setTemp(temperature()); h->setEnergy(resMgrModule->getRemainingEnergy() / e0);
        double stamp = now;
        h->setHopsToAP(isAccessPoint() ? 0 : myDistance(stamp));
        h->setStamp(stamp);
        h->setPeriod(curPeriod);
        tx(h, -1);
        setTimer(IT_HELLO, curPeriod + uniform(0, 0.05));
    } else {
        for (list<IrData>::iterator i = fa.begin(); i != fa.end(); ) {
            if (now - i->born > 30) { delete i->pkt; i = fa.erase(i); continue; }
            if (i->tries > 0 && now - i->sent >= std::min(1.0, ackTimeout * (1 << std::min(i->tries - 1, 5)))) {          // no acknowledgement from the next hop
                if (++misses[i->via] >= 3 && nt.count(i->via) && now - nt[i->via].last > 1.2 * nt[i->via].period) {  // two in a row: neighbour declared failed
                    printf("EV,DET,%d,%d,%.6f\n", self, i->via, now);
                    nt.erase(i->via);
                    changed = true;
                    if (nextHop == i->via) nextHop = -1;
                }
                if (i->tries >= (i->pkt->getAlert() && priority ? 8 : 3)) { delete i->pkt; i = fa.erase(i); continue; }
                forward(*i);
            } else if (i->tries == 0) forward(*i);
            if (!ackBE && !i->pkt->getAlert() && i->tries > 0) { delete i->pkt; i = fa.erase(i); continue; }
            ++i;
        }
        setTimer(IT_RETRY, 0.05);
    }
}
