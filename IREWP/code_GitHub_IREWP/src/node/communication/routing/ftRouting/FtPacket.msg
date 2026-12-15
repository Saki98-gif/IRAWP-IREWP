cplusplus {{
#include "RoutingPacket_m.h"
}}
class RoutingPacket;

packet FtPacket extends RoutingPacket {
    int type;
    int origin;
    int target;      // next hop, -1 = broadcast
    int pid;         // packet / request id
    int hops;
    int sinkSeq;
    double temp;
    double energy;
    string path;     // visited nodes, ",3,7,"
}
