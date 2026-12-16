//
// Generated file, do not edit! Created by nedtool 4.6 from src/node/communication/routing/wbanRouting/WbanRoutingPacket.msg.
//

// Disable warnings about unused variables, empty switch stmts, etc:
#ifdef _MSC_VER
#  pragma warning(disable:4101)
#  pragma warning(disable:4065)
#endif

#include <iostream>
#include <sstream>
#include "WbanRoutingPacket_m.h"

USING_NAMESPACE


// Another default rule (prevents compiler from choosing base class' doPacking())
template<typename T>
void doPacking(cCommBuffer *, T& t) {
    throw cRuntimeError("Parsim error: no doPacking() function for type %s or its base class (check .msg and _m.cc/h files!)",opp_typename(typeid(t)));
}

template<typename T>
void doUnpacking(cCommBuffer *, T& t) {
    throw cRuntimeError("Parsim error: no doUnpacking() function for type %s or its base class (check .msg and _m.cc/h files!)",opp_typename(typeid(t)));
}




// Template rule for outputting std::vector<T> types
template<typename T, typename A>
inline std::ostream& operator<<(std::ostream& out, const std::vector<T,A>& vec)
{
    out.put('{');
    for(typename std::vector<T,A>::const_iterator it = vec.begin(); it != vec.end(); ++it)
    {
        if (it != vec.begin()) {
            out.put(','); out.put(' ');
        }
        out << *it;
    }
    out.put('}');
    
    char buf[32];
    sprintf(buf, " (size=%u)", (unsigned int)vec.size());
    out.write(buf, strlen(buf));
    return out;
}

// Template rule which fires if a struct or class doesn't have operator<<
template<typename T>
inline std::ostream& operator<<(std::ostream& out,const T&) {return out;}

Register_Class(WbanPacket);

WbanPacket::WbanPacket(const char *name, int kind) : ::RoutingPacket(name,kind)
{
    this->type_var = 0;
    this->level_var = 0;
    this->sender_var = 0;
    this->target_var = 0;
    this->origin_var = 0;
    this->dataId_var = 0;
    this->hops_var = 0;
    this->helloSeq_var = 0;
    this->energy_var = 0;
    this->temperature_var = 0;
    this->path_var = 0;
    this->returned_var = 0;
    this->attempt_var = 0;
}

WbanPacket::WbanPacket(const WbanPacket& other) : ::RoutingPacket(other)
{
    copy(other);
}

WbanPacket::~WbanPacket()
{
}

WbanPacket& WbanPacket::operator=(const WbanPacket& other)
{
    if (this==&other) return *this;
    ::RoutingPacket::operator=(other);
    copy(other);
    return *this;
}

void WbanPacket::copy(const WbanPacket& other)
{
    this->type_var = other.type_var;
    this->level_var = other.level_var;
    this->sender_var = other.sender_var;
    this->target_var = other.target_var;
    this->origin_var = other.origin_var;
    this->dataId_var = other.dataId_var;
    this->hops_var = other.hops_var;
    this->helloSeq_var = other.helloSeq_var;
    this->energy_var = other.energy_var;
    this->temperature_var = other.temperature_var;
    this->path_var = other.path_var;
    this->returned_var = other.returned_var;
    this->attempt_var = other.attempt_var;
}

void WbanPacket::parsimPack(cCommBuffer *b)
{
    ::RoutingPacket::parsimPack(b);
    doPacking(b,this->type_var);
    doPacking(b,this->level_var);
    doPacking(b,this->sender_var);
    doPacking(b,this->target_var);
    doPacking(b,this->origin_var);
    doPacking(b,this->dataId_var);
    doPacking(b,this->hops_var);
    doPacking(b,this->helloSeq_var);
    doPacking(b,this->energy_var);
    doPacking(b,this->temperature_var);
    doPacking(b,this->path_var);
    doPacking(b,this->returned_var);
    doPacking(b,this->attempt_var);
}

void WbanPacket::parsimUnpack(cCommBuffer *b)
{
    ::RoutingPacket::parsimUnpack(b);
    doUnpacking(b,this->type_var);
    doUnpacking(b,this->level_var);
    doUnpacking(b,this->sender_var);
    doUnpacking(b,this->target_var);
    doUnpacking(b,this->origin_var);
    doUnpacking(b,this->dataId_var);
    doUnpacking(b,this->hops_var);
    doUnpacking(b,this->helloSeq_var);
    doUnpacking(b,this->energy_var);
    doUnpacking(b,this->temperature_var);
    doUnpacking(b,this->path_var);
    doUnpacking(b,this->returned_var);
    doUnpacking(b,this->attempt_var);
}

int WbanPacket::getType() const
{
    return type_var;
}

void WbanPacket::setType(int type)
{
    this->type_var = type;
}

int WbanPacket::getLevel() const
{
    return level_var;
}

void WbanPacket::setLevel(int level)
{
    this->level_var = level;
}

int WbanPacket::getSender() const
{
    return sender_var;
}

void WbanPacket::setSender(int sender)
{
    this->sender_var = sender;
}

int WbanPacket::getTarget() const
{
    return target_var;
}

void WbanPacket::setTarget(int target)
{
    this->target_var = target;
}

int WbanPacket::getOrigin() const
{
    return origin_var;
}

void WbanPacket::setOrigin(int origin)
{
    this->origin_var = origin;
}

int WbanPacket::getDataId() const
{
    return dataId_var;
}

void WbanPacket::setDataId(int dataId)
{
    this->dataId_var = dataId;
}

int WbanPacket::getHops() const
{
    return hops_var;
}

void WbanPacket::setHops(int hops)
{
    this->hops_var = hops;
}

int WbanPacket::getHelloSeq() const
{
    return helloSeq_var;
}

void WbanPacket::setHelloSeq(int helloSeq)
{
    this->helloSeq_var = helloSeq;
}

double WbanPacket::getEnergy() const
{
    return energy_var;
}

void WbanPacket::setEnergy(double energy)
{
    this->energy_var = energy;
}

double WbanPacket::getTemperature() const
{
    return temperature_var;
}

void WbanPacket::setTemperature(double temperature)
{
    this->temperature_var = temperature;
}

const char * WbanPacket::getPath() const
{
    return path_var.c_str();
}

void WbanPacket::setPath(const char * path)
{
    this->path_var = path;
}

bool WbanPacket::getReturned() const
{
    return returned_var;
}

void WbanPacket::setReturned(bool returned)
{
    this->returned_var = returned;
}

int WbanPacket::getAttempt() const
{
    return attempt_var;
}

void WbanPacket::setAttempt(int attempt)
{
    this->attempt_var = attempt;
}

class WbanPacketDescriptor : public cClassDescriptor
{
  public:
    WbanPacketDescriptor();
    virtual ~WbanPacketDescriptor();

    virtual bool doesSupport(cObject *obj) const;
    virtual const char *getProperty(const char *propertyname) const;
    virtual int getFieldCount(void *object) const;
    virtual const char *getFieldName(void *object, int field) const;
    virtual int findField(void *object, const char *fieldName) const;
    virtual unsigned int getFieldTypeFlags(void *object, int field) const;
    virtual const char *getFieldTypeString(void *object, int field) const;
    virtual const char *getFieldProperty(void *object, int field, const char *propertyname) const;
    virtual int getArraySize(void *object, int field) const;

    virtual std::string getFieldAsString(void *object, int field, int i) const;
    virtual bool setFieldAsString(void *object, int field, int i, const char *value) const;

    virtual const char *getFieldStructName(void *object, int field) const;
    virtual void *getFieldStructPointer(void *object, int field, int i) const;
};

Register_ClassDescriptor(WbanPacketDescriptor);

WbanPacketDescriptor::WbanPacketDescriptor() : cClassDescriptor("WbanPacket", "RoutingPacket")
{
}

WbanPacketDescriptor::~WbanPacketDescriptor()
{
}

bool WbanPacketDescriptor::doesSupport(cObject *obj) const
{
    return dynamic_cast<WbanPacket *>(obj)!=NULL;
}

const char *WbanPacketDescriptor::getProperty(const char *propertyname) const
{
    cClassDescriptor *basedesc = getBaseClassDescriptor();
    return basedesc ? basedesc->getProperty(propertyname) : NULL;
}

int WbanPacketDescriptor::getFieldCount(void *object) const
{
    cClassDescriptor *basedesc = getBaseClassDescriptor();
    return basedesc ? 13+basedesc->getFieldCount(object) : 13;
}

unsigned int WbanPacketDescriptor::getFieldTypeFlags(void *object, int field) const
{
    cClassDescriptor *basedesc = getBaseClassDescriptor();
    if (basedesc) {
        if (field < basedesc->getFieldCount(object))
            return basedesc->getFieldTypeFlags(object, field);
        field -= basedesc->getFieldCount(object);
    }
    static unsigned int fieldTypeFlags[] = {
        FD_ISEDITABLE,
        FD_ISEDITABLE,
        FD_ISEDITABLE,
        FD_ISEDITABLE,
        FD_ISEDITABLE,
        FD_ISEDITABLE,
        FD_ISEDITABLE,
        FD_ISEDITABLE,
        FD_ISEDITABLE,
        FD_ISEDITABLE,
        FD_ISEDITABLE,
        FD_ISEDITABLE,
        FD_ISEDITABLE,
    };
    return (field>=0 && field<13) ? fieldTypeFlags[field] : 0;
}

const char *WbanPacketDescriptor::getFieldName(void *object, int field) const
{
    cClassDescriptor *basedesc = getBaseClassDescriptor();
    if (basedesc) {
        if (field < basedesc->getFieldCount(object))
            return basedesc->getFieldName(object, field);
        field -= basedesc->getFieldCount(object);
    }
    static const char *fieldNames[] = {
        "type",
        "level",
        "sender",
        "target",
        "origin",
        "dataId",
        "hops",
        "helloSeq",
        "energy",
        "temperature",
        "path",
        "returned",
        "attempt",
    };
    return (field>=0 && field<13) ? fieldNames[field] : NULL;
}

int WbanPacketDescriptor::findField(void *object, const char *fieldName) const
{
    cClassDescriptor *basedesc = getBaseClassDescriptor();
    int base = basedesc ? basedesc->getFieldCount(object) : 0;
    if (fieldName[0]=='t' && strcmp(fieldName, "type")==0) return base+0;
    if (fieldName[0]=='l' && strcmp(fieldName, "level")==0) return base+1;
    if (fieldName[0]=='s' && strcmp(fieldName, "sender")==0) return base+2;
    if (fieldName[0]=='t' && strcmp(fieldName, "target")==0) return base+3;
    if (fieldName[0]=='o' && strcmp(fieldName, "origin")==0) return base+4;
    if (fieldName[0]=='d' && strcmp(fieldName, "dataId")==0) return base+5;
    if (fieldName[0]=='h' && strcmp(fieldName, "hops")==0) return base+6;
    if (fieldName[0]=='h' && strcmp(fieldName, "helloSeq")==0) return base+7;
    if (fieldName[0]=='e' && strcmp(fieldName, "energy")==0) return base+8;
    if (fieldName[0]=='t' && strcmp(fieldName, "temperature")==0) return base+9;
    if (fieldName[0]=='p' && strcmp(fieldName, "path")==0) return base+10;
    if (fieldName[0]=='r' && strcmp(fieldName, "returned")==0) return base+11;
    if (fieldName[0]=='a' && strcmp(fieldName, "attempt")==0) return base+12;
    return basedesc ? basedesc->findField(object, fieldName) : -1;
}

const char *WbanPacketDescriptor::getFieldTypeString(void *object, int field) const
{
    cClassDescriptor *basedesc = getBaseClassDescriptor();
    if (basedesc) {
        if (field < basedesc->getFieldCount(object))
            return basedesc->getFieldTypeString(object, field);
        field -= basedesc->getFieldCount(object);
    }
    static const char *fieldTypeStrings[] = {
        "int",
        "int",
        "int",
        "int",
        "int",
        "int",
        "int",
        "int",
        "double",
        "double",
        "string",
        "bool",
        "int",
    };
    return (field>=0 && field<13) ? fieldTypeStrings[field] : NULL;
}

const char *WbanPacketDescriptor::getFieldProperty(void *object, int field, const char *propertyname) const
{
    cClassDescriptor *basedesc = getBaseClassDescriptor();
    if (basedesc) {
        if (field < basedesc->getFieldCount(object))
            return basedesc->getFieldProperty(object, field, propertyname);
        field -= basedesc->getFieldCount(object);
    }
    switch (field) {
        default: return NULL;
    }
}

int WbanPacketDescriptor::getArraySize(void *object, int field) const
{
    cClassDescriptor *basedesc = getBaseClassDescriptor();
    if (basedesc) {
        if (field < basedesc->getFieldCount(object))
            return basedesc->getArraySize(object, field);
        field -= basedesc->getFieldCount(object);
    }
    WbanPacket *pp = (WbanPacket *)object; (void)pp;
    switch (field) {
        default: return 0;
    }
}

std::string WbanPacketDescriptor::getFieldAsString(void *object, int field, int i) const
{
    cClassDescriptor *basedesc = getBaseClassDescriptor();
    if (basedesc) {
        if (field < basedesc->getFieldCount(object))
            return basedesc->getFieldAsString(object,field,i);
        field -= basedesc->getFieldCount(object);
    }
    WbanPacket *pp = (WbanPacket *)object; (void)pp;
    switch (field) {
        case 0: return long2string(pp->getType());
        case 1: return long2string(pp->getLevel());
        case 2: return long2string(pp->getSender());
        case 3: return long2string(pp->getTarget());
        case 4: return long2string(pp->getOrigin());
        case 5: return long2string(pp->getDataId());
        case 6: return long2string(pp->getHops());
        case 7: return long2string(pp->getHelloSeq());
        case 8: return double2string(pp->getEnergy());
        case 9: return double2string(pp->getTemperature());
        case 10: return oppstring2string(pp->getPath());
        case 11: return bool2string(pp->getReturned());
        case 12: return long2string(pp->getAttempt());
        default: return "";
    }
}

bool WbanPacketDescriptor::setFieldAsString(void *object, int field, int i, const char *value) const
{
    cClassDescriptor *basedesc = getBaseClassDescriptor();
    if (basedesc) {
        if (field < basedesc->getFieldCount(object))
            return basedesc->setFieldAsString(object,field,i,value);
        field -= basedesc->getFieldCount(object);
    }
    WbanPacket *pp = (WbanPacket *)object; (void)pp;
    switch (field) {
        case 0: pp->setType(string2long(value)); return true;
        case 1: pp->setLevel(string2long(value)); return true;
        case 2: pp->setSender(string2long(value)); return true;
        case 3: pp->setTarget(string2long(value)); return true;
        case 4: pp->setOrigin(string2long(value)); return true;
        case 5: pp->setDataId(string2long(value)); return true;
        case 6: pp->setHops(string2long(value)); return true;
        case 7: pp->setHelloSeq(string2long(value)); return true;
        case 8: pp->setEnergy(string2double(value)); return true;
        case 9: pp->setTemperature(string2double(value)); return true;
        case 10: pp->setPath((value)); return true;
        case 11: pp->setReturned(string2bool(value)); return true;
        case 12: pp->setAttempt(string2long(value)); return true;
        default: return false;
    }
}

const char *WbanPacketDescriptor::getFieldStructName(void *object, int field) const
{
    cClassDescriptor *basedesc = getBaseClassDescriptor();
    if (basedesc) {
        if (field < basedesc->getFieldCount(object))
            return basedesc->getFieldStructName(object, field);
        field -= basedesc->getFieldCount(object);
    }
    switch (field) {
        default: return NULL;
    };
}

void *WbanPacketDescriptor::getFieldStructPointer(void *object, int field, int i) const
{
    cClassDescriptor *basedesc = getBaseClassDescriptor();
    if (basedesc) {
        if (field < basedesc->getFieldCount(object))
            return basedesc->getFieldStructPointer(object, field, i);
        field -= basedesc->getFieldCount(object);
    }
    WbanPacket *pp = (WbanPacket *)object; (void)pp;
    switch (field) {
        default: return NULL;
    }
}


