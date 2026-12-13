#include "RpcDispatcher.h"
#include "RpcStub.h"
#include "../Utils/Packet.h"


bool RpcDispatcher::DispatchPacket(uint64_t sessionId, Packet* packet, unsigned short type)
{
    switch (type)
    {
    case 1:
    {
        stub_->tps_CS_CHAT_REQ_LOGIN_++;

		int64_t playerId;
		Email email;
		Nickname nickname;
		SessionKey sessionKey;

        *packet >> playerId >> email >> nickname >> sessionKey;

        if (packet->IsError())
            return false;

        return stub_->CS_CHAT_REQ_LOGIN(sessionId, playerId, email, nickname, sessionKey);
    }
    case 2:
    {
        stub_->tps_SC_CHAT_RES_LOGIN_++;

		byte status;
		int64_t playerId;

        *packet >> status >> playerId;

        if (packet->IsError())
            return false;

        return stub_->SC_CHAT_RES_LOGIN(sessionId, status, playerId);
    }
    case 3:
    {
        stub_->tps_CS_CHAT_REQ_SECTOR_MOVE_++;

		int64_t playerId;
		ushort sectorX;
		ushort sectorY;

        *packet >> playerId >> sectorX >> sectorY;

        if (packet->IsError())
            return false;

        return stub_->CS_CHAT_REQ_SECTOR_MOVE(sessionId, playerId, sectorX, sectorY);
    }
    case 4:
    {
        stub_->tps_SC_CHAT_RES_SECTOR_MOVE_++;

		int64_t playerId;
		ushort sectorX;
		ushort sectorY;

        *packet >> playerId >> sectorX >> sectorY;

        if (packet->IsError())
            return false;

        return stub_->SC_CHAT_RES_SECTOR_MOVE(sessionId, playerId, sectorX, sectorY);
    }
    case 5:
    {
        stub_->tps_CS_CHAT_REQ_CHAT_++;

		int64_t playerId;
		Chat chat;

        *packet >> playerId >> chat;

        if (packet->IsError())
            return false;

        return stub_->CS_CHAT_REQ_CHAT(sessionId, playerId, chat);
    }
    case 6:
    {
        stub_->tps_SC_CHAT_RES_CHAT_++;

		int64_t playerId;
		Email email;
		Nickname nickname;
		Chat chat;

        *packet >> playerId >> email >> nickname >> chat;

        if (packet->IsError())
            return false;

        return stub_->SC_CHAT_RES_CHAT(sessionId, playerId, email, nickname, chat);
    }
    case 7:
    {
        stub_->tps_CS_CHAT_REQ_HEARTBEAT_++;


        *packet;

        if (packet->IsError())
            return false;

        return stub_->CS_CHAT_REQ_HEARTBEAT(sessionId);
    }
    case 101:
    {
        stub_->tps_CS_LOGIN_REQ_LOGIN_++;

		int64_t userId;
		SessionKey sessionKey;

        *packet >> userId >> sessionKey;

        if (packet->IsError())
            return false;

        return stub_->CS_LOGIN_REQ_LOGIN(sessionId, userId, sessionKey);
    }
    case 102:
    {
        stub_->tps_SC_LOGIN_RES_LOGIN_++;

		int64_t userId;
		byte status;
		Email email;
		Nickname nickname;
		IpAddress gameServerIp;
		ushort gameServerPort;
		IpAddress chatServerIp;
		ushort chatServerPort;

        *packet >> userId >> status >> email >> nickname >> gameServerIp >> gameServerPort >> chatServerIp >> chatServerPort;

        if (packet->IsError())
            return false;

        return stub_->SC_LOGIN_RES_LOGIN(sessionId, userId, status, email, nickname, gameServerIp, gameServerPort, chatServerIp, chatServerPort);
    }
    case 1001:
    {
        stub_->tps_CS_GAME_REQ_LOGIN_++;

		int64_t playerId;
		SessionKey sessionKey;
		int version;

        *packet >> playerId >> sessionKey >> version;

        if (packet->IsError())
            return false;

        return stub_->CS_GAME_REQ_LOGIN(sessionId, playerId, sessionKey, version);
    }
    case 1002:
    {
        stub_->tps_SC_GAME_RES_LOGIN_++;

		byte status;
		int64_t playerId;

        *packet >> status >> playerId;

        if (packet->IsError())
            return false;

        return stub_->SC_GAME_RES_LOGIN(sessionId, status, playerId);
    }
    case 5000:
    {
        stub_->tps_CS_GAME_REQ_ECHO_++;

		int64_t playerId;
		int64_t sendTick;

        *packet >> playerId >> sendTick;

        if (packet->IsError())
            return false;

        return stub_->CS_GAME_REQ_ECHO(sessionId, playerId, sendTick);
    }
    case 5001:
    {
        stub_->tps_SC_GAME_RES_ECHO_++;

		int64_t playerId;
		int64_t sendTick;

        *packet >> playerId >> sendTick;

        if (packet->IsError())
            return false;

        return stub_->SC_GAME_RES_ECHO(sessionId, playerId, sendTick);
    }
    case 5002:
    {
        stub_->tps_CS_GAME_REQ_HEARTBEAT_++;


        *packet;

        if (packet->IsError())
            return false;

        return stub_->CS_GAME_REQ_HEARTBEAT(sessionId);
    }
    case 20001:
    {
        stub_->tps_SS_MONITOR_REQ_LOGIN_++;

		int serverNo;

        *packet >> serverNo;

        if (packet->IsError())
            return false;

        return stub_->SS_MONITOR_REQ_LOGIN(sessionId, serverNo);
    }
    case 20002:
    {
        stub_->tps_SS_MONITOR_REQ_UPDATE_++;

		byte dataType;
		int dataValue;
		int timeStamp;

        *packet >> dataType >> dataValue >> timeStamp;

        if (packet->IsError())
            return false;

        return stub_->SS_MONITOR_REQ_UPDATE(sessionId, dataType, dataValue, timeStamp);
    }
    case 25001:
    {
        stub_->tps_CS_MONITOR_REQ_TOOL_LOGIN_++;

		MonitorLoginKey loginKey;

        *packet >> loginKey;

        if (packet->IsError())
            return false;

        return stub_->CS_MONITOR_REQ_TOOL_LOGIN(sessionId, loginKey);
    }
    case 25002:
    {
        stub_->tps_SC_MONITOR_RES_TOOL_LOGIN_++;

		byte status;

        *packet >> status;

        if (packet->IsError())
            return false;

        return stub_->SC_MONITOR_RES_TOOL_LOGIN(sessionId, status);
    }
    case 25003:
    {
        stub_->tps_SC_MONITOR_RES_TOOL_UPDATE_++;

		byte serverNo;
		byte dataType;
		int dataValue;
		int timeStamp;

        *packet >> serverNo >> dataType >> dataValue >> timeStamp;

        if (packet->IsError())
            return false;

        return stub_->SC_MONITOR_RES_TOOL_UPDATE(sessionId, serverNo, dataType, dataValue, timeStamp);
    }
    default:
    {
        return false;
    }
    }
}
