#pragma once
#include <vector>

class NetServer;

class RpcProxy
{
public:

    void CS_CHAT_REQ_LOGIN(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, SessionKey& sessionKey);
    void SC_CHAT_RES_LOGIN(uint64_t sessionId, byte status, int64_t playerId);
    void CS_CHAT_REQ_SECTOR_MOVE(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY);
    void SC_CHAT_RES_SECTOR_MOVE(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY);
    void CS_CHAT_REQ_CHAT(uint64_t sessionId, int64_t playerId, Chat& chat);
    void SC_CHAT_RES_CHAT(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, Chat& chat);
    void CS_CHAT_REQ_HEARTBEAT(uint64_t sessionId);
    void CS_LOGIN_REQ_LOGIN(uint64_t sessionId, int64_t userId, SessionKey& sessionKey);
    void SC_LOGIN_RES_LOGIN(uint64_t sessionId, int64_t userId, byte status, Email& email, Nickname& nickname, IpAddress& gameServerIp, ushort gameServerPort, IpAddress& chatServerIp, ushort chatServerPort);
    void CS_GAME_REQ_LOGIN(uint64_t sessionId, int64_t playerId, SessionKey& sessionKey, int version);
    void SC_GAME_RES_LOGIN(uint64_t sessionId, byte status, int64_t playerId);
    void CS_GAME_REQ_ECHO(uint64_t sessionId, int64_t playerId, int64_t sendTick);
    void SC_GAME_RES_ECHO(uint64_t sessionId, int64_t playerId, int64_t sendTick);
    void CS_GAME_REQ_HEARTBEAT(uint64_t sessionId);
    void SS_MONITOR_REQ_LOGIN(uint64_t sessionId, int serverNo);
    void SS_MONITOR_REQ_UPDATE(uint64_t sessionId, byte dataType, int dataValue, int timeStamp);
    void CS_MONITOR_REQ_TOOL_LOGIN(uint64_t sessionId, MonitorLoginKey& loginKey);
    void SC_MONITOR_RES_TOOL_LOGIN(uint64_t sessionId, byte status);
    void SC_MONITOR_RES_TOOL_UPDATE(uint64_t sessionId, byte serverNo, byte dataType, int dataValue, int timeStamp);
    void CS_CHAT_REQ_LOGIN(std::vector<uint64_t>& sessionIds, int64_t playerId, Email& email, Nickname& nickname, SessionKey& sessionKey);
    void SC_CHAT_RES_LOGIN(std::vector<uint64_t>& sessionIds, byte status, int64_t playerId);
    void CS_CHAT_REQ_SECTOR_MOVE(std::vector<uint64_t>& sessionIds, int64_t playerId, ushort sectorX, ushort sectorY);
    void SC_CHAT_RES_SECTOR_MOVE(std::vector<uint64_t>& sessionIds, int64_t playerId, ushort sectorX, ushort sectorY);
    void CS_CHAT_REQ_CHAT(std::vector<uint64_t>& sessionIds, int64_t playerId, Chat& chat);
    void SC_CHAT_RES_CHAT(std::vector<uint64_t>& sessionIds, int64_t playerId, Email& email, Nickname& nickname, Chat& chat);
    void CS_CHAT_REQ_HEARTBEAT(std::vector<uint64_t>& sessionIds);
    void CS_LOGIN_REQ_LOGIN(std::vector<uint64_t>& sessionIds, int64_t userId, SessionKey& sessionKey);
    void SC_LOGIN_RES_LOGIN(std::vector<uint64_t>& sessionIds, int64_t userId, byte status, Email& email, Nickname& nickname, IpAddress& gameServerIp, ushort gameServerPort, IpAddress& chatServerIp, ushort chatServerPort);
    void CS_GAME_REQ_LOGIN(std::vector<uint64_t>& sessionIds, int64_t playerId, SessionKey& sessionKey, int version);
    void SC_GAME_RES_LOGIN(std::vector<uint64_t>& sessionIds, byte status, int64_t playerId);
    void CS_GAME_REQ_ECHO(std::vector<uint64_t>& sessionIds, int64_t playerId, int64_t sendTick);
    void SC_GAME_RES_ECHO(std::vector<uint64_t>& sessionIds, int64_t playerId, int64_t sendTick);
    void CS_GAME_REQ_HEARTBEAT(std::vector<uint64_t>& sessionIds);
    void SS_MONITOR_REQ_LOGIN(std::vector<uint64_t>& sessionIds, int serverNo);
    void SS_MONITOR_REQ_UPDATE(std::vector<uint64_t>& sessionIds, byte dataType, int dataValue, int timeStamp);
    void CS_MONITOR_REQ_TOOL_LOGIN(std::vector<uint64_t>& sessionIds, MonitorLoginKey& loginKey);
    void SC_MONITOR_RES_TOOL_LOGIN(std::vector<uint64_t>& sessionIds, byte status);
    void SC_MONITOR_RES_TOOL_UPDATE(std::vector<uint64_t>& sessionIds, byte serverNo, byte dataType, int dataValue, int timeStamp);

    NetServer* owner_;
};
