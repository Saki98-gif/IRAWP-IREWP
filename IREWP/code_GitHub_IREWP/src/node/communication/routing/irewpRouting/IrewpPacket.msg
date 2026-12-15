cplusplus {{
#include "RoutingPacket_m.h"
}}
class RoutingPacket;

packet IrewpPacket extends RoutingPacket {
    int type;
    int origin;
    int pid;
    int target;          // next hop, -1 = broadcast
    bool alert;
    bool isAP;
    int hopsToAP;        // Hello: advertised distance to an access point
    double period;       // Hello: current period of the sender
    double stamp;        // Hello: time at which the access point issued this information
    double temp;
    double energy;
    string path;         // nodes crossed, ",5,9,"
}
