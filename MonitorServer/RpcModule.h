// -------------------------------------------------
// 
// 직렬화 버퍼에 담을 타입 전역 오버로딩
// RPC 클래스 컴파일
//
// -------------------------------------------------
#pragma once
#include <vector>
#include <string>

#include "Utils/Packet.h"


inline Packet& operator<<(Packet& packet, std::string& str)
{
	packet << static_cast<short>(str.size());

	packet.Write(str.data(), static_cast<short>(str.size()));
	return packet;
}

inline Packet& operator>>(Packet& packet, std::string& str)
{
	short size = 0;

	packet >> size;
	str.resize(size);

	packet.Read(const_cast<char*>(str.data()), size);
	return packet;
}

template<typename T>
inline Packet& operator<<(Packet& packet, std::vector<T>& vec)
{
	packet << static_cast<short>(vec.size());

	for (auto& v : vec)
	{
		packet << v;
	}

	return packet;
}

template<typename T>
inline Packet& operator>>(Packet& packet, std::vector<T>& vec)
{
	short size = 0;

	packet >> size;

	T data;

	for (int i = 0; i < size; i++)
	{
		packet >> data;
		vec.push_back(data);
	}

	return packet;
}

struct Email
{
	wchar_t email_[20];

	Email() = default;

	Email(const std::string& email);
};

struct Nickname
{
	wchar_t nickname_[20];

	Nickname() = default;

	Nickname(const std::string& nickname);
};

struct SessionKey
{
	char sessionKey_[64];
};

struct Chat
{
	short len_;
	wchar_t chat_[100];

	Chat() = default;

	Chat(const wchar_t* chat)
	{
		wcscpy_s(chat_, 100, chat);
		len_ = static_cast<short>(wcslen(chat_) * sizeof(wchar_t));
	}
};

struct IpAddress
{
	wchar_t ipAddress_[16]{};

	IpAddress() = default;

	IpAddress(const std::string& ipAddress);
};

struct MonitorLoginKey
{
	char loginKey_[32];
};


inline Packet& operator<<(Packet& packet, Email& email)
{
	packet.Write(reinterpret_cast<char*>(email.email_), sizeof(Email));
	return packet;
}

inline Packet& operator>>(Packet& packet, Email& email)
{
	packet.Read(reinterpret_cast<char*>(email.email_), sizeof(Email));
	return packet;
}

inline Packet& operator<<(Packet& packet, Nickname& nickname)
{
	packet.Write(reinterpret_cast<char*>(nickname.nickname_), sizeof(Nickname));
	return packet;
}

inline Packet& operator>>(Packet& packet, Nickname& nickname)
{
	packet.Read(reinterpret_cast<char*>(nickname.nickname_), sizeof(Nickname));
	return packet;
}

inline Packet& operator<<(Packet& packet, SessionKey& sessionKey)
{
	packet.Write(reinterpret_cast<char*>(sessionKey.sessionKey_), sizeof(SessionKey));
	return packet;
}

inline Packet& operator>>(Packet& packet, SessionKey& sessionKey)
{
	packet.Read(reinterpret_cast<char*>(sessionKey.sessionKey_), sizeof(SessionKey));
	return packet;
}

inline Packet& operator<<(Packet& packet, Chat& chat)
{
	packet << chat.len_;
	packet.Write(reinterpret_cast<char*>(chat.chat_), chat.len_);
	return packet;
}

inline Packet& operator>>(Packet& packet, Chat& chat)
{
	packet >> chat.len_;
	packet.Read(reinterpret_cast<char*>(chat.chat_), chat.len_);
	return packet;
}

inline Packet& operator<<(Packet& packet, IpAddress& ipAddress)
{
	packet.Write(reinterpret_cast<char*>(ipAddress.ipAddress_), sizeof(IpAddress));
	return packet;
}

inline Packet& operator>>(Packet& packet, IpAddress& ipAddress)
{
	packet.Read(reinterpret_cast<char*>(ipAddress.ipAddress_), sizeof(IpAddress));
	return packet;
}

inline Packet& operator<<(Packet& packet, MonitorLoginKey& loginKey)
{
	packet.Write(reinterpret_cast<char*>(loginKey.loginKey_), sizeof(MonitorLoginKey));
	return packet;
}

inline Packet& operator>>(Packet& packet, MonitorLoginKey& loginKey)
{
	packet.Read(reinterpret_cast<char*>(loginKey.loginKey_), sizeof(MonitorLoginKey));
	return packet;
}
