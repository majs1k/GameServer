using System.Buffers.Binary;
using System.Security.Cryptography;

namespace WinFormsTcpChatClient;

/// <summary>
/// 서버 NET_HEADER:
/// byte code, short size, byte randKey, byte checksum (총 5바이트)
/// checksum + body 영역만 서버와 동일한 방식으로 암호화한다.
/// </summary>
internal static class PacketCodec
{
    public const byte PacketCode = 119;
    public const byte PacketKey = 50;
    public const int HeaderSize = 5;

    // 서버의 실제 패킷 최대 크기 설정을 확인한 뒤 필요하면 조정한다.
    // 현재는 short size로 표현 가능한 범위에서 방어적으로 제한한다.
    public const int MaxBodySize = short.MaxValue;

    public static byte[] CreatePacket(ushort protocol, Action<BinaryWriter> writePayload)
    {
        using var bodyStream = new MemoryStream();
        using (var writer = new BinaryWriter(bodyStream, System.Text.Encoding.UTF8, leaveOpen: true))
        {
            writer.Write(protocol); // Windows x86/x64 서버와 동일한 little-endian
            writePayload(writer);
            writer.Flush();
        }

        byte[] body = bodyStream.ToArray();
        if (body.Length > MaxBodySize)
            throw new InvalidOperationException($"패킷 본문이 너무 큽니다: {body.Length} bytes");

        byte randKey = (byte)RandomNumberGenerator.GetInt32(0, 256);
        byte checksum = CalculateChecksum(body);

        // 암호화 입력은 [checksum][body...]
        byte[] encrypted = new byte[body.Length + 1];
        encrypted[0] = checksum;
        Buffer.BlockCopy(body, 0, encrypted, 1, body.Length);
        EncodeInPlace(encrypted, randKey);

        byte[] packet = new byte[HeaderSize + body.Length];
        packet[0] = PacketCode;
        BinaryPrimitives.WriteInt16LittleEndian(packet.AsSpan(1, 2), (short)body.Length);
        packet[3] = randKey;
        Buffer.BlockCopy(encrypted, 0, packet, 4, encrypted.Length);
        return packet;
    }

    public static byte[] DecodeBody(byte[] header, byte[] encryptedChecksumAndBody)
    {
        if (header.Length != HeaderSize)
            throw new ArgumentException("헤더 길이가 올바르지 않습니다.", nameof(header));
        if (header[0] != PacketCode)
            throw new InvalidDataException($"잘못된 PACKET_CODE: {header[0]}");

        short signedSize = BinaryPrimitives.ReadInt16LittleEndian(header.AsSpan(1, 2));
        if (signedSize < 0 || signedSize > MaxBodySize)
            throw new InvalidDataException($"잘못된 본문 크기: {signedSize}");
        if (encryptedChecksumAndBody.Length != signedSize + 1)
            throw new InvalidDataException("수신 본문 길이가 헤더와 일치하지 않습니다.");

        byte[] decoded = (byte[])encryptedChecksumAndBody.Clone();
        DecodeInPlace(decoded, header[3]);

        byte receivedChecksum = decoded[0];
        byte[] body = new byte[signedSize];
        Buffer.BlockCopy(decoded, 1, body, 0, body.Length);

        byte calculatedChecksum = CalculateChecksum(body);
        if (receivedChecksum != calculatedChecksum)
            throw new InvalidDataException(
                $"체크섬 오류: 수신={receivedChecksum}, 계산={calculatedChecksum}");

        return body;
    }

    private static byte CalculateChecksum(ReadOnlySpan<byte> body)
    {
        int sum = 0;
        foreach (byte value in body)
            sum = (sum + value) & 0xFF;
        return (byte)sum;
    }

    // C++ unsigned char 연산과 동일하게 각 단계에서 0~255로 순환한다.
    private static void EncodeInPlace(Span<byte> buffer, byte randKey)
    {
        int p = 0;
        int e = 0;

        for (int s = 0; s < buffer.Length; s++)
        {
            p = buffer[s] ^ ((p + randKey + s + 1) & 0xFF);
            e = p ^ ((e + PacketKey + s + 1) & 0xFF);
            buffer[s] = (byte)e;
        }
    }

    private static void DecodeInPlace(Span<byte> buffer, byte randKey)
    {
        int oldE = 0;
        int oldP = 0;

        for (int s = 0; s < buffer.Length; s++)
        {
            int p = buffer[s] ^ ((oldE + PacketKey + s + 1) & 0xFF);
            int decoded = p ^ ((oldP + randKey + s + 1) & 0xFF);

            oldE = buffer[s];
            oldP = p;
            buffer[s] = (byte)decoded;
        }
    }
}
