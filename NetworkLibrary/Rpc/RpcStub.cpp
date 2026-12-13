#include "RpcStub.h"


bool RpcStub::CS_CHAT_REQ_LOGIN(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, SessionKey& sessionKey)
{
    return true;
}

bool RpcStub::SC_CHAT_RES_LOGIN(uint64_t sessionId, byte status, int64_t playerId)
{
    return true;
}

bool RpcStub::CS_CHAT_REQ_SECTOR_MOVE(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY)
{
    return true;
}

bool RpcStub::SC_CHAT_RES_SECTOR_MOVE(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY)
{
    return true;
}

bool RpcStub::CS_CHAT_REQ_CHAT(uint64_t sessionId, int64_t playerId, Chat& chat)
{
    return true;
}

bool RpcStub::SC_CHAT_RES_CHAT(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, Chat& chat)
{
    return true;
}

bool RpcStub::CS_CHAT_REQ_HEARTBEAT(uint64_t sessionId)
{
    return true;
}

bool RpcStub::CS_LOGIN_REQ_LOGIN(uint64_t sessionId, int64_t userId, SessionKey& sessionKey)
{
    return true;
}

bool RpcStub::SC_LOGIN_RES_LOGIN(uint64_t sessionId, int64_t userId, byte status, Email& email, Nickname& nickname, IpAddress& gameServerIp, ushort gameServerPort, IpAddress& chatServerIp, ushort chatServerPort)
{
    return true;
}

bool RpcStub::CS_GAME_REQ_LOGIN(uint64_t sessionId, int64_t playerId, SessionKey& sessionKey, int version)
{
    return true;
}

bool RpcStub::SC_GAME_RES_LOGIN(uint64_t sessionId, byte status, int64_t playerId)
{
    return true;
}

bool RpcStub::CS_GAME_REQ_ECHO(uint64_t sessionId, int64_t playerId, int64_t sendTick)
{
    return true;
}

bool RpcStub::SC_GAME_RES_ECHO(uint64_t sessionId, int64_t playerId, int64_t sendTick)
{
    return true;
}

bool RpcStub::CS_GAME_REQ_HEARTBEAT(uint64_t sessionId)
{
    return true;
}

bool RpcStub::SS_MONITOR_REQ_LOGIN(uint64_t sessionId, int serverNo)
{
    return true;
}

bool RpcStub::SS_MONITOR_REQ_UPDATE(uint64_t sessionId, byte dataType, int dataValue, int timeStamp)
{
    return true;
}

bool RpcStub::CS_MONITOR_REQ_TOOL_LOGIN(uint64_t sessionId, MonitorLoginKey& loginKey)
{
    return true;
}

bool RpcStub::SC_MONITOR_RES_TOOL_LOGIN(uint64_t sessionId, byte status)
{
    return true;
}

bool RpcStub::SC_MONITOR_RES_TOOL_UPDATE(uint64_t sessionId, byte serverNo, byte dataType, int dataValue, int timeStamp)
{
    return true;
}
