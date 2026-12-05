#pragma once

class RpcStub;
class Packet;

class RpcDispatcher
{
public:

    bool DispatchPacket(uint64_t sessionId, Packet* packet, unsigned short type);

    RpcStub* stub_;
};

inline RpcDispatcher g_Dispatcher;
