cplusplus {{
#include "RoutingPacket_m.h"
}}

class RoutingPacket;

packet WbanPacket extends RoutingPacket {
	int type;		// 0 Hello, 1 donnees, 2 ACK
	int level;		// 0 best effort, 1 alerte non critique, 2 alerte critique
	int sender;		// dernier emetteur
	int target;		// prochain saut vise (-1 = diffusion)
	int origin;
	int dataId;
	int hops;		// Hello : distance au sink de l'emetteur
	int helloSeq;
	double energy;
	double temperature;
	string path;
	bool returned;		// paquet renvoye a son expediteur (noeud bloque)
	int attempt;		// numero de l'envoi d'une alerte
}
