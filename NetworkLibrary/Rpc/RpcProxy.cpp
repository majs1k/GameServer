#include "RpcProxy.h"
#include "../Utils/Packet.h"


void RpcProxy::CS_CHAT_REQ_LOGIN(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, SessionKey& sessionKey)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(1);
    *packet << playerId << email << nickname << sessionKey;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::SC_CHAT_RES_LOGIN(uint64_t sessionId, byte status, int64_t playerId)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(2);
    *packet << status << playerId;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::CS_CHAT_REQ_SECTOR_MOVE(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(3);
    *packet << playerId << sectorX << sectorY;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::SC_CHAT_RES_SECTOR_MOVE(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(4);
    *packet << playerId << sectorX << sectorY;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::CS_CHAT_REQ_CHAT(uint64_t sessionId, int64_t playerId, Chat& chat)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(5);
    *packet << playerId << chat;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::SC_CHAT_RES_CHAT(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, Chat& chat)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(6);
    *packet << playerId << email << nickname << chat;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::CS_CHAT_REQ_HEARTBEAT(uint64_t sessionId)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(7);
    *packet;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::CS_LOGIN_REQ_LOGIN(uint64_t sessionId, int64_t userId, SessionKey& sessionKey)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(101);
    *packet << userId << sessionKey;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::SC_LOGIN_RES_LOGIN(uint64_t sessionId, int64_t userId, byte status, Email& email, Nickname& nickname, IpAddress& gameServerIp, ushort gameServerPort, IpAddress& chatServerIp, ushort chatServerPort)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(102);
    *packet << userId << status << email << nickname << gameServerIp << gameServerPort << chatServerIp << chatServerPort;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::CS_GAME_REQ_LOGIN(uint64_t sessionId, int64_t playerId, SessionKey& sessionKey, int version)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(1001);
    *packet << playerId << sessionKey << version;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::SC_GAME_RES_LOGIN(uint64_t sessionId, byte status, int64_t playerId)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(1002);
    *packet << status << playerId;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::CS_GAME_REQ_ECHO(uint64_t sessionId, int64_t playerId, int64_t sendTick)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(5000);
    *packet << playerId << sendTick;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::SC_GAME_RES_ECHO(uint64_t sessionId, int64_t playerId, int64_t sendTick)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(5001);
    *packet << playerId << sendTick;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::CS_GAME_REQ_HEARTBEAT(uint64_t sessionId)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(5002);
    *packet;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::SS_MONITOR_REQ_LOGIN(uint64_t sessionId, int serverNo)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(20001);
    *packet << serverNo;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::SS_MONITOR_REQ_UPDATE(uint64_t sessionId, byte dataType, int dataValue, int timeStamp)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(20002);
    *packet << dataType << dataValue << timeStamp;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::CS_MONITOR_REQ_TOOL_LOGIN(uint64_t sessionId, MonitorLoginKey& loginKey)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(25001);
    *packet << loginKey;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::SC_MONITOR_RES_TOOL_LOGIN(uint64_t sessionId, byte status)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(25002);
    *packet << status;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}

void RpcProxy::SC_MONITOR_RES_TOOL_UPDATE(uint64_t sessionId, byte serverNo, byte dataType, int dataValue, int timeStamp)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(25003);
    *packet << serverNo << dataType << dataValue << timeStamp;

    owner_->SendPacket(sessionId, packet);

    packet->Free();
}


void RpcProxy::CS_CHAT_REQ_LOGIN(std::vector<uint64_t>& sessionIds, int64_t playerId, Email& email, Nickname& nickname, SessionKey& sessionKey)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(1);
    *packet << playerId << email << nickname << sessionKey;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::SC_CHAT_RES_LOGIN(std::vector<uint64_t>& sessionIds, byte status, int64_t playerId)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(2);
    *packet << status << playerId;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::CS_CHAT_REQ_SECTOR_MOVE(std::vector<uint64_t>& sessionIds, int64_t playerId, ushort sectorX, ushort sectorY)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(3);
    *packet << playerId << sectorX << sectorY;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::SC_CHAT_RES_SECTOR_MOVE(std::vector<uint64_t>& sessionIds, int64_t playerId, ushort sectorX, ushort sectorY)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(4);
    *packet << playerId << sectorX << sectorY;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::CS_CHAT_REQ_CHAT(std::vector<uint64_t>& sessionIds, int64_t playerId, Chat& chat)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(5);
    *packet << playerId << chat;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::SC_CHAT_RES_CHAT(std::vector<uint64_t>& sessionIds, int64_t playerId, Email& email, Nickname& nickname, Chat& chat)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(6);
    *packet << playerId << email << nickname << chat;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::CS_CHAT_REQ_HEARTBEAT(std::vector<uint64_t>& sessionIds)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(7);
    *packet;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::CS_LOGIN_REQ_LOGIN(std::vector<uint64_t>& sessionIds, int64_t userId, SessionKey& sessionKey)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(101);
    *packet << userId << sessionKey;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::SC_LOGIN_RES_LOGIN(std::vector<uint64_t>& sessionIds, int64_t userId, byte status, Email& email, Nickname& nickname, IpAddress& gameServerIp, ushort gameServerPort, IpAddress& chatServerIp, ushort chatServerPort)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(102);
    *packet << userId << status << email << nickname << gameServerIp << gameServerPort << chatServerIp << chatServerPort;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::CS_GAME_REQ_LOGIN(std::vector<uint64_t>& sessionIds, int64_t playerId, SessionKey& sessionKey, int version)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(1001);
    *packet << playerId << sessionKey << version;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::SC_GAME_RES_LOGIN(std::vector<uint64_t>& sessionIds, byte status, int64_t playerId)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(1002);
    *packet << status << playerId;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::CS_GAME_REQ_ECHO(std::vector<uint64_t>& sessionIds, int64_t playerId, int64_t sendTick)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(5000);
    *packet << playerId << sendTick;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::SC_GAME_RES_ECHO(std::vector<uint64_t>& sessionIds, int64_t playerId, int64_t sendTick)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(5001);
    *packet << playerId << sendTick;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::CS_GAME_REQ_HEARTBEAT(std::vector<uint64_t>& sessionIds)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(5002);
    *packet;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::SS_MONITOR_REQ_LOGIN(std::vector<uint64_t>& sessionIds, int serverNo)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(20001);
    *packet << serverNo;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::SS_MONITOR_REQ_UPDATE(std::vector<uint64_t>& sessionIds, byte dataType, int dataValue, int timeStamp)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(20002);
    *packet << dataType << dataValue << timeStamp;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::CS_MONITOR_REQ_TOOL_LOGIN(std::vector<uint64_t>& sessionIds, MonitorLoginKey& loginKey)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(25001);
    *packet << loginKey;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::SC_MONITOR_RES_TOOL_LOGIN(std::vector<uint64_t>& sessionIds, byte status)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(25002);
    *packet << status;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}

void RpcProxy::SC_MONITOR_RES_TOOL_UPDATE(std::vector<uint64_t>& sessionIds, byte serverNo, byte dataType, int dataValue, int timeStamp)
{
    Packet* packet = packetPool_.Alloc();
    packet->Initialize(sizeof(NET_HEADER));

    *packet << static_cast<unsigned short>(25003);
    *packet << serverNo << dataType << dataValue << timeStamp;

    for (auto& sessionId : sessionIds)
    {
        owner_->SendPacket(sessionId, packet);
    }

    packet->Free();
}
