package node.communication.routing.wbanRouting;

// HEALTH (memoire Hachemane & Hadjkali, 2022) et IRAWP (article), reconstruction.
simple WbanRouting like node.communication.routing.iRouting
{
 parameters:
	bool collectTraceInfo = default(false);
	int maxNetFrameSize = default (0);
	int netDataFrameOverhead = default (10);
	int netBufferSize = default (32);

	string protocol = default("HEALTH");	// "HEALTH" ou "IRAWP"
	double helloInterval = default(1);		// s (hypothese)
	double ackTimeout = default(0.2);		// s (hypothese)
	int maxRetries = default(3);			// hypothese
	double tMax = default(37.001);			// memoire, tableau III.3
	double alphaT = default(37.00175);		// memoire, tableau III.3
	double alphaE = default(0.5);			// memoire, tableau III.3
	bool secondarySink = default(false);	// IRAWP : sink secondaire
	int replicaOf = default(-1);			// IRAWP : replique du capteur indique
	int alertEvery = default(0);			// 1 paquet sur N est une alerte (0 = aucune)
	bool criticalSensor = default(false);
	double highPowerDbm = default(-10);
	double lowPowerDbm = default(-20);
	bool ackRelay = default(true);
	bool syncCopy = default(false);
	bool overhear = default(false);		// le sink secondaire ecoute au lieu de recevoir des copies
	bool syncLowPower = default(false);	// copie vers le sink secondaire a faible puissance
	int syncBatch = default(3);		// nombre de paquets copies dans une meme trame
	bool linkFail = default(true);
	// variantes pour l'etude d'ablation (comportement normal par defaut)
	bool noReplica = default(false);		// la replique ne prend jamais le relais
	bool thermalAware = default(true);		// false : la temperature est ignoree (routage et alerte niveau 0)
	bool priorities = default(true);		// false : file FIFO, pas de priorites
	double overheatAt = default(-1);	// s : surchauffe forcee (test de l'alerte de niveau 0)

 gates:
	output toCommunicationModule;
	output toMacModule;
	input fromCommunicationModule;
	input fromMacModule;
	input fromCommModuleResourceMgr;
	input fromCommModuleTemperatureMgr;
}
