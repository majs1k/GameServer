#pragma once
#include <atomic>

class RpcStub
{
    friend class RpcDispatcher;

public:

    virtual ~RpcStub() = default;

    virtual bool CS_CHAT_REQ_LOGIN(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, SessionKey& sessionKey);
    virtual bool SC_CHAT_RES_LOGIN(uint64_t sessionId, byte status, int64_t playerId);
    virtual bool CS_CHAT_REQ_SECTOR_MOVE(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY);
    virtual bool SC_CHAT_RES_SECTOR_MOVE(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY);
    virtual bool CS_CHAT_REQ_CHAT(uint64_t sessionId, int64_t playerId, Chat& chat);
    virtual bool SC_CHAT_RES_CHAT(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, Chat& chat);
    virtual bool CS_CHAT_REQ_HEARTBEAT(uint64_t sessionId);
    virtual bool CS_LOGIN_REQ_LOGIN(uint64_t sessionId, int64_t userId, SessionKey& sessionKey);
    virtual bool SC_LOGIN_RES_LOGIN(uint64_t sessionId, int64_t userId, byte status, Email& email, Nickname& nickname, IpAddress& gameServerIp, ushort gameServerPort, IpAddress& chatServerIp, ushort chatServerPort);
    virtual bool CS_GAME_REQ_LOGIN(uint64_t sessionId, int64_t playerId, SessionKey& sessionKey, int version);
    virtual bool SC_GAME_RES_LOGIN(uint64_t sessionId, byte status, int64_t playerId);
    virtual bool CS_GAME_REQ_ECHO(uint64_t sessionId, int64_t playerId, int64_t sendTick);
    virtual bool SC_GAME_RES_ECHO(uint64_t sessionId, int64_t playerId, int64_t sendTick);
    virtual bool CS_GAME_REQ_HEARTBEAT(uint64_t sessionId);
    virtual bool SS_MONITOR_REQ_LOGIN(uint64_t sessionId, int serverNo);
    virtual bool SS_MONITOR_REQ_UPDATE(uint64_t sessionId, byte dataType, int dataValue, int timeStamp);
    virtual bool CS_MONITOR_REQ_TOOL_LOGIN(uint64_t sessionId, MonitorLoginKey& loginKey);
    virtual bool SC_MONITOR_RES_TOOL_LOGIN(uint64_t sessionId, byte status);
    virtual bool SC_MONITOR_RES_TOOL_UPDATE(uint64_t sessionId, byte serverNo, byte dataType, int dataValue, int timeStamp);

protected:

    std::atomic<int> tps_CS_CHAT_REQ_LOGIN_{0};
    std::atomic<int> tps_SC_CHAT_RES_LOGIN_{0};
    std::atomic<int> tps_CS_CHAT_REQ_SECTOR_MOVE_{0};
    std::atomic<int> tps_SC_CHAT_RES_SECTOR_MOVE_{0};
    std::atomic<int> tps_CS_CHAT_REQ_CHAT_{0};
    std::atomic<int> tps_SC_CHAT_RES_CHAT_{0};
    std::atomic<int> tps_CS_CHAT_REQ_HEARTBEAT_{0};
    std::atomic<int> tps_CS_LOGIN_REQ_LOGIN_{0};
    std::atomic<int> tps_SC_LOGIN_RES_LOGIN_{0};
    std::atomic<int> tps_CS_GAME_REQ_LOGIN_{0};
    std::atomic<int> tps_SC_GAME_RES_LOGIN_{0};
    std::atomic<int> tps_CS_GAME_REQ_ECHO_{0};
    std::atomic<int> tps_SC_GAME_RES_ECHO_{0};
    std::atomic<int> tps_CS_GAME_REQ_HEARTBEAT_{0};
    std::atomic<int> tps_SS_MONITOR_REQ_LOGIN_{0};
    std::atomic<int> tps_SS_MONITOR_REQ_UPDATE_{0};
    std::atomic<int> tps_CS_MONITOR_REQ_TOOL_LOGIN_{0};
    std::atomic<int> tps_SC_MONITOR_RES_TOOL_LOGIN_{0};
    std::atomic<int> tps_SC_MONITOR_RES_TOOL_UPDATE_{0};
};
