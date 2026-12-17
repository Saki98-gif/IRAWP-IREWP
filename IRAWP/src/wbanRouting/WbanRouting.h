#ifndef _WBANROUTING_H_
#define _WBANROUTING_H_

#include <map>
#include <set>
#include <deque>
#include <string>
#include "VirtualRouting.h"
#include "BaselineBANMac.h"
#include "RadioSupportFunctions.h"
#include "WbanRoutingPacket_m.h"

using namespace std;

class WbanRouting : public VirtualRouting {
 private:
	struct Neighbour { int hops; double energy, temperature; int helloSeq; };
	struct Pending { WbanPacket *pkt; int tries; simtime_t due; };

	bool irawp;
	double helloInterval, ackTimeout, tMax, alphaT, alphaE, highPower, lowPower;
	int maxRetries, alertEvery, myHops, lastSeq, dataCount;
	bool criticalSensor, high, isSink, secondary;
	int replicaOf;
	simtime_t lastSinkHello;
	double overheatAt;			// injection de defaut pour le test du niveau 0
	bool inactive;
	int faultCount;
	void checkHealth();
	deque<Pending> deferred;		// alertes non acquittees gardees pour plus tard
	map<long, int> pred;			// expediteur de chaque paquet relaye (retour)
	set< pair<long, int> > relayed, ackRelayed;
	int failCount;
	bool ackRelay, syncCopy, linkFail, noReplica, thermalAware, priorities;
	bool syncLowPower;
	int syncBatch, batchBytes, batchCnt; string batchIds;
	void flushSync();
	map<int,double> lastHeard;	// instant du dernier Hello entendu de chaque voisin
	map<int, double> rel;	// fiabilite de reception des Hello de chaque voisin (0..1)
	int failPeriods;
	set<int> reported;		// voisins deja signales en panne
	int rank(WbanPacket *p);
	void enqueue(WbanPacket *p);
	int coolest(const string &path);
	void sendSystemAlert(int type, int dataId, int subject);
	void sendAck(WbanPacket *p);
	void takeOver();
	map<int, Neighbour> table;
	map<int, Pending> pending;			// alertes en attente d'ACK (cle : dataId)
	set<long> seen;						// (origine, dataId) deja traites
	deque<WbanPacket *> waiting;		// pas de prochain saut pour l'instant

	long key(int origin, int id) { return (long)origin * 10000000L + id; }
	double temperature();
	double energy() { return resMgrModule->getRemainingEnergy() / 18720.0; }
	void sendHello(int seq);
	int nextBestEffort(WbanPacket *);
	int nextShortest(const string &path);
	void route(WbanPacket *);
	void send(WbanPacket *, int target);
	void boost();
	void sendAlert(WbanPacket *);

 protected:
	void startup();
	void finish();
	void fromApplicationLayer(cPacket *, const char *);
	void fromMacLayer(cPacket *, int, double, double);
	void timerFiredCallback(int);
};
#endif
