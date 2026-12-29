/* HEALTH et IRAWP : reconstruction a partir du memoire (2022) et de l'article. Voir README pour les ecarts. */
#include "WbanRouting.h"

Define_Module(WbanRouting);

enum { T_HELLO = 0, T_RETRY = 1, T_POWER = 2, T_WAIT = 3, T_DEFER = 4, T_SYNC = 5, T_RESTORE = 6 };
enum { W_HELLO = 0, W_DATA = 1, W_ACK = 2, W_FAULT = 3, W_FAIL = 4, W_SYNC = 5 };	// niveau 0, voisin en panne, copie entre sinks

static bool inPath(const string &path, int n) {
	stringstream s; s << "|" << n << "|";
	return path.find(s.str()) != string::npos;
}

void WbanRouting::startup() {
	irawp = string(par("protocol").stringValue()) == "IRAWP";
	helloInterval = par("helloInterval"); ackTimeout = par("ackTimeout");
	tMax = par("tMax"); alphaT = par("alphaT"); alphaE = par("alphaE");
	highPower = par("highPowerDbm"); lowPower = par("lowPowerDbm");
	maxRetries = par("maxRetries"); alertEvery = par("alertEvery");
	criticalSensor = par("criticalSensor");
	myHops = self == 0 ? 0 : 1000; lastSeq = 0; dataCount = 0; high = false;
	isSink = self == 0; lastSinkHello = 0;
	secondary = irawp && (bool)par("secondarySink");
	replicaOf = irawp ? (int)par("replicaOf") : -1;
	noReplica = par("noReplica"); thermalAware = par("thermalAware"); priorities = par("priorities");
	overheatAt = par("overheatAt"); inactive = false; faultCount = 0; failCount = 0; ackRelay = par("ackRelay"); syncCopy = par("syncCopy"); linkFail = par("linkFail"); syncBatch = par("syncBatch"); syncLowPower = par("syncLowPower"); batchBytes = 0; batchCnt = 0; batchIds = "";
	setTimer(T_DEFER, 1.0); failPeriods = 10;
	declareOutput("Wban");
	if (self == 0) setTimer(T_HELLO, 0.5);
	setTimer(T_RETRY, ackTimeout);
	setTimer(T_WAIT, 0.1);
}

double WbanRouting::temperature() {
	if (!thermalAware) return 37.0;
	if (overheatAt >= 0 && simTime() >= overheatAt) return 38.0;
	double t = tempMgrModule->getSensorTemperature();
	return t > 0 ? t : 37.0;
}

void WbanRouting::sendHello(int seq) {
	WbanPacket *p = new WbanPacket("WBAN hello", NETWORK_LAYER_PACKET);
	p->setType(W_HELLO); p->setSender(isSink ? 0 : self); p->setTarget(-1); p->setHops(myHops);
	p->setHelloSeq(seq); p->setEnergy(energy()); p->setTemperature(temperature());
	p->setSource(SELF_NETWORK_ADDRESS);
	p->setByteLength(netDataFrameOverhead + 8);
	toMacLayer(p, BROADCAST_MAC_ADDRESS);
}

/* Prochain saut best effort */
int WbanRouting::nextBestEffort(WbanPacket *p) {
	if (table.count(0)) return 0;
	int best = -1, backup = -1;
	for (map<int, Neighbour>::iterator it = table.begin(); it != table.end(); ++it) {
		Neighbour &n = it->second;
		if (inPath(p->getPath(), it->first)) continue;
		if (irawp) {
			// organigramme de l'article : moins de sauts, puis temperature basse, puis energie haute
			if (n.hops > myHops || n.temperature >= alphaT) continue;
			if (best < 0 || n.hops < table[best].hops ||
				(n.hops == table[best].hops && (n.temperature < table[best].temperature ||
				(n.temperature == table[best].temperature && n.energy > table[best].energy))))
				best = it->first;
		} else {
			// HEALTH : cout E/T parmi les voisins qui respectent les seuils (algorithme II.13)
			if (n.temperature < tMax && n.energy > alphaE) {
				double c = n.energy / n.temperature;
				if (best < 0 || c > table[best].energy / table[best].temperature) best = it->first;
			} else if (n.temperature < alphaT && (backup < 0 || n.energy > table[backup].energy)) {
				backup = it->first;
			}
		}
	}
	return best >= 0 ? best : backup;
}

/* Alertes non critiques : plus court chemin en evitant les noeuds chauds.
 * (Le memoire decouvre ce chemin par RREQ/RREP ; ici il vient des messages Hello.) */
int WbanRouting::nextShortest(const string &path) {
	if (table.count(0)) return 0;
	int best = -1;
	for (map<int, Neighbour>::iterator it = table.begin(); it != table.end(); ++it) {
		Neighbour &n = it->second;
		if (inPath(path, it->first) || n.temperature >= alphaT || n.hops > myHops) continue;
		if (best < 0 || n.hops < table[best].hops) best = it->first;
	}
	return best;
}

void WbanRouting::send(WbanPacket *p, int target) {
	p->setSender(self); p->setTarget(target);
	// le nom porte la priorite, utilisee par la file de la couche MAC
	static const char *names[] = { "WBAN p0", "WBAN p1", "WBAN p2", "WBAN p3" };
	p->setName(names[rank(p)]);
	toMacLayer(p, target < 0 ? BROADCAST_MAC_ADDRESS : target);
}

/* Priorite : alerte critique et ACK > alerte non critique > alerte systeme > best effort */
int WbanRouting::rank(WbanPacket *p) {
	if (!priorities) return 0;
	if (p->getType() == W_ACK || p->getLevel() == 2) return 3;
	if (p->getType() == W_FAULT || p->getType() == W_FAIL) return 1;
	return p->getType() == W_DATA && p->getLevel() == 1 ? 2 : 0;
}

void WbanRouting::enqueue(WbanPacket *p) {
	if ((int)waiting.size() >= netBufferSize) { collectOutput("Wban", "file pleine"); delete p; return; }
	deque<WbanPacket *>::iterator it = waiting.begin();
	while (it != waiting.end() && rank(*it) >= rank(p)) ++it;
	waiting.insert(it, p);
}

/* IRAWP, alerte niveau 1 sans voisin admissible : le voisin le moins chaud */
int WbanRouting::coolest(const string &path) {
	int best = -1;
	for (map<int, Neighbour>::iterator it = table.begin(); it != table.end(); ++it) {
		if (inPath(path, it->first)) continue;
		if (best < 0 || it->second.temperature < table[best].temperature) best = it->first;
	}
	return best;
}

void WbanRouting::route(WbanPacket *p) {
	int next = p->getLevel() == 0 ? nextBestEffort(p) : nextShortest(p->getPath());
	if (next < 0 && irawp && p->getLevel() > 0) next = coolest(p->getPath());
	long k = key(p->getOrigin(), p->getDataId());
	stringstream s; s << p->getPath() << "|" << self << "|";
	if (next < 0) {
		if (p->getOrigin() != self && pred.count(k)) {		// bloque : retour a l'expediteur
			p->setPath(s.str().c_str());
			p->setReturned(true);
			trace() << "RETURN";
			send(p, pred[k]);
			return;
		}
		p->setPath("");
		enqueue(p);
		return;
	}
	p->setPath(s.str().c_str());
	send(p, next);
}

void WbanRouting::flushSync() {
	if (batchCnt == 0) return;
	WbanPacket *c = new WbanPacket("WBAN sync", NETWORK_LAYER_PACKET);
	c->setType(W_SYNC); c->setOrigin(0); c->setDataId(0); c->setPath(batchIds.c_str());
	c->setSource(SELF_NETWORK_ADDRESS);
	c->setByteLength(batchBytes);
	if (syncLowPower) { toMacLayer(createRadioCommand(SET_TX_OUTPUT, lowPower)); setTimer(T_RESTORE, 0.03); }
	send(c, 1);
	batchCnt = 0; batchBytes = 0; batchIds = "";
}

void WbanRouting::boost() {
	if (!high && !isSink) { toMacLayer(createRadioCommand(SET_TX_OUTPUT, highPower)); high = true; }
	setTimer(T_POWER, 0.02);
}

/* Alerte critique : HEALTH = diffusion a puissance elevee (algorithme II.4) ;
 * IRAWP niveau 2 = diffusion dans tout le reseau, sans contrainte. */
void WbanRouting::sendAlert(WbanPacket *p) {
	if (p->getLevel() == 2) {
		if (!irawp) boost();
		send(p, -1);
	} else {
		route(p);
	}
}

void WbanRouting::sendAck(WbanPacket *p) {
	WbanPacket *a = new WbanPacket("WBAN ack", NETWORK_LAYER_PACKET);
	a->setType(W_ACK); a->setOrigin(p->getOrigin()); a->setDataId(p->getDataId()); a->setAttempt(p->getAttempt());
	a->setSource(SELF_NETWORK_ADDRESS);
	a->setByteLength(netDataFrameOverhead);
	boost();
	send(a, -1);
}

/* Alerte systeme envoyee au sink avec acquittement (niveau 0 ou voisin en panne) */
void WbanRouting::sendSystemAlert(int type, int dataId, int subject) {
	WbanPacket *p = new WbanPacket("WBAN system", NETWORK_LAYER_PACKET);
	p->setType(type); p->setLevel(1); p->setOrigin(self); p->setDataId(dataId); p->setPath("");
	p->setHops(subject);
	p->setSource(SELF_NETWORK_ADDRESS);
	p->setByteLength(netDataFrameOverhead + 8);
	p->setEnergy(energy()); p->setTemperature(temperature());
	seen.insert(key(self, dataId));
	Pending w; w.pkt = p->dup(); w.tries = 0; w.due = simTime() + ackTimeout;
	pending[dataId] = w;
	sendAlert(p);
}

/* IRAWP, niveau 0 : batterie < alphaE ou temperature > alphaT. Le noeud previent le sink (avec ACK)
 * puis devient inactif (ni donnees, ni relais, ni Hello) : sa replique prend alors le relais. */
void WbanRouting::checkHealth() {
	bool fault = energy() < alphaE || temperature() > alphaT;
	if (!fault) { inactive = false; return; }
	if (inactive) return;
	inactive = true;
	trace() << "LEVEL0 SENT";
	sendSystemAlert(W_FAULT, 1000000 + faultCount++, self);
}

void WbanRouting::fromApplicationLayer(cPacket *pkt, const char *destination) {
	WbanPacket *p = new WbanPacket("WBAN data", NETWORK_LAYER_PACKET);
	encapsulatePacket(p, pkt);
	int id = dataCount++;
	if (inactive) { delete p; return; }
	// meme numerotation que le capteur primaire : la replique avance meme quand elle est inactive
	if (replicaOf >= 0 && (noReplica || !(lastSeq > 5 && !table.count(replicaOf)))) { delete p; return; }
	int level = 0;
	if (alertEvery > 0 && id % alertEvery == alertEvery - 1) level = criticalSensor ? 2 : 1;
	p->setType(W_DATA); p->setLevel(level); p->setOrigin(self); p->setDataId(id); p->setPath("");
	seen.insert(key(self, id));
	if (level > 0) {
		Pending w; w.pkt = p->dup(); w.tries = 0; w.due = simTime() + ackTimeout;
		pending[id] = w;
		sendAlert(p);
	} else {
		route(p);
	}
}

void WbanRouting::fromMacLayer(cPacket *pkt, int lastHop, double rssi, double lqi) {
	WbanPacket *p = dynamic_cast<WbanPacket *>(pkt);
	if (!p) return;

	if (p->getType() == W_HELLO) {
		Neighbour n = { p->getHops(), p->getEnergy(), p->getTemperature(), p->getHelloSeq() };
		int s = p->getSender();
		// fiabilite du lien : 1 si chaque Hello est recu, baisse a chaque Hello manque
		if (lastHeard.count(s)) { int gap = (int)((simTime().dbl() - lastHeard[s]) / helloInterval + 0.5); if (gap < 1) gap = 1; rel[s] = rel[s] * pow(0.9, gap) + 0.1; } else rel[s] = 0.1;
		table[s] = n; reported.erase(s); lastHeard[s] = simTime().dbl();
		if (p->getSender() == 0) lastSinkHello = simTime();
		if (!isSink && p->getHelloSeq() > lastSeq) {
			lastSeq = p->getHelloSeq(); lastSinkHello = simTime();	// un Hello plus recent, meme relaye, prouve que le sink emet
			if (!inactive) setTimer(T_HELLO, uniform(0.005, 0.05));	// rediffusion avec gigue
		}
		return;
	}

	if (p->getType() == W_ACK) {
		int id = p->getDataId();
		long k = key(p->getOrigin(), id);
		if (p->getOrigin() == self) {
			if (pending.count(id)) { delete pending[id].pkt; pending.erase(id); }
			for (deque<Pending>::iterator it = deferred.begin(); it != deferred.end(); ++it)
				if (it->pkt->getDataId() == id) { delete it->pkt; deferred.erase(it); break; }
		} else if (irawp && ackRelay && !isSink && !inactive && pred.count(k) &&
				ackRelayed.insert(make_pair(k, p->getAttempt())).second) {
			send(p->dup(), -1);		// l'ACK remonte vers la source
		}
		return;
	}

	if (p->getType() == W_SYNC) {	// copie recue du sink principal
		if (self != 0 && p->getTarget() == self) {
			stringstream ids(p->getPath()); string it;
			while (getline(ids, it, ',')) if (!it.empty()) trace() << "SYNCED " << it;
		}
		return;
	}

	if (secondary && !isSink && p->getTarget() == 0 && p->getType() == W_DATA) {	// donnee ecoutee
		if (seen.insert(key(p->getOrigin(), p->getDataId())).second)
			trace() << "SYNCED " << p->getOrigin() << " " << p->getDataId();
		return;
	}
	if (p->getTarget() >= 0 && p->getTarget() != self && !(isSink && p->getTarget() == 0)) return;
	long k = key(p->getOrigin(), p->getDataId());

	if (isSink) {
		if (p->getLevel() > 0) sendAck(p);
		if (seen.insert(k).second) {
			if (p->getType() == W_FAULT) { trace() << "LEVEL0 RECEIVED " << p->getOrigin(); return; }
			if (p->getType() == W_FAIL) { trace() << "LINKFAIL " << p->getOrigin() << " " << p->getHops(); return; }
			if (self == 0) {
				if (irawp && syncCopy) {		// copie systematique vers le sink secondaire
					stringstream e; e << p->getOrigin() << " " << p->getDataId() << ",";
					batchIds += e.str(); batchBytes += p->getByteLength();
					if (++batchCnt >= syncBatch) flushSync(); else setTimer(T_SYNC, 1.0);
					trace() << "GOT " << p->getOrigin() << " " << p->getDataId();
				}
				if (irawp && !syncCopy) trace() << "GOT " << p->getOrigin() << " " << p->getDataId();
				toApplicationLayer(decapsulatePacket(p));
			}
			else trace() << "DELIVERED " << p->getOrigin() << " " << p->getDataId();
		}
		return;
	}
	if (inactive) return;

	if (p->getReturned()) {		// un voisin bloque nous renvoie le paquet : autre route
		WbanPacket *back = p->dup();
		back->setReturned(false);
		route(back);
		return;
	}
	if (p->getOrigin() == self) return;
	if (!relayed.insert(make_pair(k, p->getAttempt())).second) return;	// deja relaye (cet envoi)
	pred[k] = p->getSender();

	WbanPacket *copy = p->dup();
	if (copy->getLevel() == 2) {
		if (irawp) send(copy, -1);				// inondation
		else if (table.count(0)) { boost(); send(copy, 0); }	// HEALTH : voisins du sink
		else delete copy;
	} else {
		route(copy);
	}
}

void WbanRouting::timerFiredCallback(int index) {
	switch (index) {
		case T_HELLO:
			if (isSink) {
				sendHello(++lastSeq);
				setTimer(T_HELLO, helloInterval);
			} else {
				myHops = 1000;
				vector<int> lost;
				for (map<int, Neighbour>::iterator it = table.begin(); it != table.end();) {
					if (it->second.helloSeq + 3 < lastSeq) { table.erase(it++); continue; }
					if (it->second.helloSeq >= lastSeq - 1 && it->second.hops + 1 < myHops) myHops = it->second.hops + 1;
					++it;
				}
				for (map<int,double>::iterator h = lastHeard.begin(); h != lastHeard.end(); ++h)
					if (h->first != 0 && simTime().dbl() - h->second > failPeriods * helloInterval && rel[h->first] >= 0.8 && reported.insert(h->first).second) lost.push_back(h->first);
				sendHello(lastSeq);
				if (irawp && linkFail)
					for (size_t i = 0; i < lost.size(); i++)
						sendSystemAlert(W_FAIL, 2000000 + failCount++, lost[i]);
			}
			break;
		case T_RETRY:
			for (map<int, Pending>::iterator it = pending.begin(); it != pending.end();) {
				if (it->second.due > simTime()) { ++it; continue; }
				if (it->second.tries >= maxRetries) {
					// IRAWP : toute alerte est gardee ; HEALTH : les alertes critiques seulement
					if ((irawp || it->second.pkt->getLevel() == 2) && (int)deferred.size() < netBufferSize) {
						deferred.push_back(it->second);
					} else {
						collectOutput("Wban", "alerte sans ACK");
						delete it->second.pkt;
					}
					pending.erase(it++); continue;
				}
				it->second.tries++; it->second.due = simTime() + ackTimeout;
				it->second.pkt->setAttempt(it->second.pkt->getAttempt() + 1);
				sendAlert(it->second.pkt->dup());
				++it;
			}
			setTimer(T_RETRY, ackTimeout);
			break;
		case T_DEFER:		// une alerte en attente par seconde
			for (deque<Pending>::iterator it = deferred.begin(); it != deferred.end(); ++it) {
			// un noeud inactif ne renvoie que sa propre alerte de niveau 0
			if (inactive && it->pkt->getType() != W_FAULT) continue;
			Pending w = *it; deferred.erase(it);
			w.tries = maxRetries; w.due = simTime() + ackTimeout;
			w.pkt->setAttempt(w.pkt->getAttempt() + 1);
			pending[w.pkt->getDataId()] = w;
			sendAlert(w.pkt->dup());
        break;
    }
    setTimer(T_DEFER, 1.0);
    break;
		case T_RESTORE:
			toMacLayer(createRadioCommand(SET_TX_OUTPUT, highPower));
			break;
		case T_SYNC:
			flushSync();
			break;
		case T_POWER:
			if (!isSink) toMacLayer(createRadioCommand(SET_TX_OUTPUT, lowPower));
			high = false;
			break;
		case T_WAIT: {
			if (irawp && !isSink) checkHealth();
			if (secondary && !isSink && lastSinkHello > 0 && simTime() - lastSinkHello > 3 * helloInterval) takeOver();
			deque<WbanPacket *> todo; todo.swap(waiting);
			while (!todo.empty()) { WbanPacket *p = todo.front(); todo.pop_front(); route(p); }
			setTimer(T_WAIT, 0.1);
			break;
		}
	}
}

void WbanRouting::finish() {
	for (map<int, Pending>::iterator it = pending.begin(); it != pending.end(); ++it) delete it->second.pkt;
	while (!deferred.empty()) { delete deferred.front().pkt; deferred.pop_front(); }
	while (!waiting.empty()) { delete waiting.front(); waiting.pop_front(); }
	VirtualRouting::finish();
}

void WbanRouting::takeOver() {
	BaselineBANMac *mac = check_and_cast<BaselineBANMac *>(getParentModule()->getSubmodule("MAC"));
	mac->takeOver();
	isSink = true; myHops = 0; table.erase(0);
	toMacLayer(createRadioCommand(SET_TX_OUTPUT, highPower));
	trace() << "TAKEOVER";
	sendHello(++lastSeq);
	setTimer(T_HELLO, helloInterval);
}
