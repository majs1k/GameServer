using System.Buffers.Binary;
using System.Net.Sockets;
using System.Text;

namespace WinFormsTcpChatClient;

public sealed class MainForm : Form
{
    private const ushort CsChatReqLogin = 1;
    private const ushort ScChatResLogin = 2;
    private const ushort CsChatReqSectorMove = 3;
    private const ushort ScChatResSectorMove = 4;
    private const ushort CsChatReqChat = 5;
    private const ushort ScChatResChat = 6;

    private readonly TextBox _ipText = new() { Text = "127.0.0.1", Width = 130 };
    private readonly TextBox _portText = new() { Text = "12001", Width = 75 };
    private readonly Button _connectButton = new() { Text = "연결", AutoSize = true };

    private readonly TextBox _playerIdText = new() { Text = "1", Width = 100 };
    private readonly TextBox _nicknameText = new() { Width = 140 };
    private readonly Button _loginButton = new() { Text = "로그인", AutoSize = true };

    private readonly NumericUpDown _sectorX = new() { Minimum = 0, Maximum = 49, Width = 65 };
    private readonly NumericUpDown _sectorY = new() { Minimum = 0, Maximum = 49, Width = 65 };
    private readonly Button _sectorButton = new() { Text = "섹터 이동", AutoSize = true };

    private readonly RichTextBox _chatLog = new()
    {
        ReadOnly = true,
        Dock = DockStyle.Fill,
        BackColor = SystemColors.Window,
        DetectUrls = false
    };
    private readonly TextBox _chatInput = new() { Dock = DockStyle.Fill };
    private readonly Button _sendButton = new() { Text = "전송", AutoSize = true };

    private TcpClient? _client;
    private NetworkStream? _stream;
    private CancellationTokenSource? _receiveCts;
    private readonly SemaphoreSlim _sendLock = new(1, 1);
    private bool _closing;

    public MainForm()
    {
        Text = "TCP 채팅 클라이언트";
        Width = 850;
        Height = 650;
        MinimumSize = new Size(650, 450);
        StartPosition = FormStartPosition.CenterScreen;

        BuildUi();

        _connectButton.Click += async (_, _) => await ToggleConnectionAsync();
        _loginButton.Click += async (_, _) => await LoginAsync();
        _sectorButton.Click += async (_, _) => await MoveSectorAsync();
        _sendButton.Click += async (_, _) => await SendChatAsync();
        _chatInput.KeyDown += async (_, e) =>
        {
            if (e.KeyCode == Keys.Enter && !e.Shift)
            {
                e.SuppressKeyPress = true;
                await SendChatAsync();
            }
        };

        FormClosing += (_, _) => CleanupConnection();
        UpdateControls();
    }

    private void BuildUi()
    {
        var root = new TableLayoutPanel
        {
            Dock = DockStyle.Fill,
            ColumnCount = 1,
            RowCount = 4,
            Padding = new Padding(8)
        };
        root.RowStyles.Add(new RowStyle(SizeType.AutoSize));
        root.RowStyles.Add(new RowStyle(SizeType.AutoSize));
        root.RowStyles.Add(new RowStyle(SizeType.AutoSize));
        root.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
        Controls.Add(root);

        var connection = MakeFlowPanel();
        connection.Controls.Add(new Label { Text = "서버 IP", AutoSize = true, Margin = new Padding(3, 8, 3, 3) });
        connection.Controls.Add(_ipText);
        connection.Controls.Add(new Label { Text = "Port", AutoSize = true, Margin = new Padding(10, 8, 3, 3) });
        connection.Controls.Add(_portText);
        connection.Controls.Add(_connectButton);
        root.Controls.Add(connection, 0, 0);

        var login = MakeFlowPanel();
        login.Controls.Add(new Label { Text = "Player ID", AutoSize = true, Margin = new Padding(3, 8, 3, 3) });
        login.Controls.Add(_playerIdText);
        login.Controls.Add(new Label { Text = "Nickname", AutoSize = true, Margin = new Padding(10, 8, 3, 3) });
        login.Controls.Add(_nicknameText);
        login.Controls.Add(_loginButton);
        root.Controls.Add(login, 0, 1);

        var sector = MakeFlowPanel();
        sector.Controls.Add(new Label { Text = "Sector X (0~49)", AutoSize = true, Margin = new Padding(3, 8, 3, 3) });
        sector.Controls.Add(_sectorX);
        sector.Controls.Add(new Label { Text = "Sector Y (0~49)", AutoSize = true, Margin = new Padding(10, 8, 3, 3) });
        sector.Controls.Add(_sectorY);
        sector.Controls.Add(_sectorButton);
        root.Controls.Add(sector, 0, 2);

        var chatArea = new TableLayoutPanel
        {
            Dock = DockStyle.Fill,
            ColumnCount = 2,
            RowCount = 2,
            Padding = new Padding(0, 8, 0, 0)
        };
        chatArea.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
        chatArea.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));
        chatArea.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
        chatArea.RowStyles.Add(new RowStyle(SizeType.AutoSize));
        chatArea.Controls.Add(_chatLog, 0, 0);
        chatArea.SetColumnSpan(_chatLog, 2);
        chatArea.Controls.Add(_chatInput, 0, 1);
        chatArea.Controls.Add(_sendButton, 1, 1);
        root.Controls.Add(chatArea, 0, 3);
    }

    private static FlowLayoutPanel MakeFlowPanel() => new()
    {
        Dock = DockStyle.Fill,
        AutoSize = true,
        WrapContents = true,
        FlowDirection = FlowDirection.LeftToRight,
        Padding = new Padding(0, 3, 0, 3)
    };

    private async Task ToggleConnectionAsync()
    {
        if (_client?.Connected == true)
        {
            CleanupConnection();
            AppendLog("[시스템] 연결을 종료했습니다.");
            UpdateControls();
            return;
        }

        if (!int.TryParse(_portText.Text, out int port) || port is < 1 or > 65535)
        {
            MessageBox.Show("Port는 1~65535 사이의 숫자여야 합니다.");
            return;
        }

        try
        {
            _connectButton.Enabled = false;
            var client = new TcpClient();
            await client.ConnectAsync(_ipText.Text.Trim(), port);

            _client = client;
            _stream = client.GetStream();
            _receiveCts = new CancellationTokenSource();

            AppendLog($"[시스템] {_ipText.Text}:{port} 연결 성공");
            _ = ReceiveLoopAsync(_stream, _receiveCts.Token);
        }
        catch (Exception ex)
        {
            AppendLog($"[오류] 연결 실패: {ex.Message}");
            CleanupConnection();
        }
        finally
        {
            UpdateControls();
        }
    }

    private async Task LoginAsync()
    {
        if (!TryGetPlayerId(out long playerId))
            return;

        string nickname = _nicknameText.Text;
        if (nickname.Length == 0)
        {
            MessageBox.Show("Nickname을 입력하세요.");
            return;
        }

        // C++ wchar_t[20]이므로 널 종료 문자를 위해 최대 19 UTF-16 코드 단위.
        if (nickname.Length > 19)
        {
            MessageBox.Show("Nickname은 UTF-16 기준 최대 19자까지 입력할 수 있습니다.");
            return;
        }

        byte[] packet = PacketCodec.CreatePacket(CsChatReqLogin, writer =>
        {
            writer.Write(playerId);
            WriteFixedUtf16(writer, "", 20);          // Email: 현재 사용하지 않으므로 0으로 채움
            WriteFixedUtf16(writer, nickname, 20);    // Nickname: wchar_t[20]
            writer.Write(new byte[64]);               // SessionKey: 현재 사용하지 않으므로 0으로 채움
        });

        await SendPacketAsync(packet, "로그인 요청 전송");
    }

    private async Task MoveSectorAsync()
    {
        if (!TryGetPlayerId(out long playerId))
            return;

        byte[] packet = PacketCodec.CreatePacket(CsChatReqSectorMove, writer =>
        {
            writer.Write(playerId);
            writer.Write((ushort)_sectorX.Value);
            writer.Write((ushort)_sectorY.Value);
        });

        await SendPacketAsync(packet, $"섹터 이동 요청 전송 ({_sectorX.Value}, {_sectorY.Value})");
    }

    private async Task SendChatAsync()
    {
        if (!TryGetPlayerId(out long playerId))
            return;

        string message = _chatInput.Text;
        if (string.IsNullOrWhiteSpace(message))
            return;

        // C++ Chat은 wchar_t chat_[100]에 wcscpy_s를 사용하므로
        // 널 종료 문자를 제외하고 최대 99 UTF-16 코드 단위.
        if (message.Length > 99)
        {
            MessageBox.Show("채팅은 UTF-16 기준 최대 99자까지 입력할 수 있습니다.");
            return;
        }

        byte[] chatBytes = Encoding.Unicode.GetBytes(message); // UTF-16LE, NUL 미포함
        if (chatBytes.Length > short.MaxValue)
        {
            MessageBox.Show("채팅 메시지가 너무 깁니다.");
            return;
        }

        byte[] packet = PacketCodec.CreatePacket(CsChatReqChat, writer =>
        {
            writer.Write(playerId);
            writer.Write((short)chatBytes.Length); // C++ len_은 문자 수가 아니라 바이트 수
            writer.Write(chatBytes);
        });

        await SendPacketAsync(packet, "채팅 전송");
        if (_client?.Connected == true)
            _chatInput.Clear();
    }

    private async Task SendPacketAsync(byte[] packet, string description)
    {
        NetworkStream? stream = _stream;
        if (stream is null || _client?.Connected != true)
        {
            AppendLog("[오류] 서버에 연결되어 있지 않습니다.");
            return;
        }

        try
        {
            await _sendLock.WaitAsync();
            try
            {
                await stream.WriteAsync(packet);
                await stream.FlushAsync();
            }
            finally
            {
                _sendLock.Release();
            }

            //AppendLog($"[송신] {description} ({packet.Length} bytes)");
        }
        catch (Exception ex)
        {
            AppendLog($"[오류] 송신 실패: {ex.Message}");
            CleanupConnection();
            UpdateControls();
        }
    }

    private async Task ReceiveLoopAsync(NetworkStream stream, CancellationToken cancellationToken)
    {
        byte[] header = new byte[PacketCodec.HeaderSize];

        try
        {
            while (!cancellationToken.IsCancellationRequested)
            {
                await ReadExactlyAsync(stream, header, cancellationToken);

                if (header[0] != PacketCodec.PacketCode)
                    throw new InvalidDataException($"잘못된 패킷 코드: {header[0]}");

                short signedBodySize = BinaryPrimitives.ReadInt16LittleEndian(header.AsSpan(1, 2));
                if (signedBodySize < 0 || signedBodySize > PacketCodec.MaxBodySize)
                    throw new InvalidDataException($"잘못된 패킷 크기: {signedBodySize}");

                // 헤더에는 checksum이 이미 포함되어 있으므로
                // 실제 TCP 수신은 bodySize만큼만 한다.
                byte[] receivedBody = new byte[signedBodySize];

                await ReadExactlyAsync(stream, receivedBody, cancellationToken);

                // 복호화 함수에는 [checksum][body] 형태로 전달
                byte[] encrypted = new byte[signedBodySize + 1];

                encrypted[0] = header[4];

                Buffer.BlockCopy(
                    receivedBody, 0,
                    encrypted, 1,
                    signedBodySize
                );

                byte[] body = PacketCodec.DecodeBody(header, encrypted);
                HandleServerPacket(body);
            }
        }
        catch (OperationCanceledException) when (cancellationToken.IsCancellationRequested)
        {
            // 사용자가 연결을 끊은 정상 종료
        }
        catch (EndOfStreamException)
        {
            if (!cancellationToken.IsCancellationRequested)
                AppendLog("[시스템] 서버가 연결을 종료했습니다.");
        }
        catch (Exception ex)
        {
            if (!cancellationToken.IsCancellationRequested)
                AppendLog($"[수신 오류] {ex.Message}");
        }
        finally
        {
            if (!cancellationToken.IsCancellationRequested)
            {
                BeginInvokeIfPossible(() =>
                {
                    CleanupConnection();
                    UpdateControls();
                });
            }
        }
    }

    private static async Task ReadExactlyAsync(
        NetworkStream stream, byte[] buffer, CancellationToken cancellationToken)
    {
        int offset = 0;
        while (offset < buffer.Length)
        {
            int read = await stream.ReadAsync(buffer.AsMemory(offset, buffer.Length - offset), cancellationToken);
            if (read == 0)
                throw new EndOfStreamException("서버 연결이 종료되었습니다.");
            offset += read;
        }
    }

    private void HandleServerPacket(byte[] body)
    {
        if (body.Length < sizeof(ushort))
            throw new InvalidDataException("프로토콜 번호가 없는 패킷입니다.");

        ushort protocol = BinaryPrimitives.ReadUInt16LittleEndian(body.AsSpan(0, 2));

        switch (protocol)
        {
            case ScChatResLogin:
                AppendLog("[시스템] 로그인 성공");
                break;

            case ScChatResSectorMove:
                AppendLog("[시스템] 섹터 진입 완료");
                break;

            case ScChatResChat:
                HandleChatResponse(body);
                break;

            default:
                AppendLog($"[수신] 알 수 없거나 처리하지 않는 프로토콜: {protocol}, {body.Length} bytes");
                break;
        }
    }

    private void HandleChatResponse(byte[] body)
    {
        // ushort protocol + int64 playerId + Email[40] + Nickname[40] + short chatLen + chat bytes
        const int minimumSize = 2 + 8 + 40 + 40 + 2;
        if (body.Length < minimumSize)
            throw new InvalidDataException("SC_CHAT_RES_CHAT 패킷 길이가 너무 짧습니다.");

        int offset = 2;
        long playerId = BinaryPrimitives.ReadInt64LittleEndian(body.AsSpan(offset, 8));
        offset += 8;

        // Email은 현재 UI에 표시하지 않지만 wire offset을 맞추기 위해 건너뜀.
        offset += 40;

        string nickname = ReadFixedUtf16(body.AsSpan(offset, 40));
        offset += 40;

        short chatLength = BinaryPrimitives.ReadInt16LittleEndian(body.AsSpan(offset, 2));
        offset += 2;

        if (chatLength < 0 || chatLength > body.Length - offset || (chatLength % 2) != 0)
            throw new InvalidDataException($"SC_CHAT_RES_CHAT의 chat 길이가 잘못되었습니다: {chatLength}");

        string message = Encoding.Unicode.GetString(body, offset, chatLength);
        //AppendLog($"{nickname} ({playerId}): {message}");
        AppendLog($"{nickname}: {message}");
    }

    private static void WriteFixedUtf16(BinaryWriter writer, string value, int wcharCapacity)
    {
        byte[] field = new byte[wcharCapacity * 2];
        byte[] encoded = Encoding.Unicode.GetBytes(value);

        // 마지막 wchar_t는 NUL 종료 문자 공간으로 남겨둔다.
        int maxBytes = (wcharCapacity - 1) * 2;
        if (encoded.Length > maxBytes)
            throw new ArgumentException($"문자열은 최대 {wcharCapacity - 1} UTF-16 코드 단위여야 합니다.");

        Buffer.BlockCopy(encoded, 0, field, 0, encoded.Length);
        writer.Write(field);
    }

    private static string ReadFixedUtf16(ReadOnlySpan<byte> bytes)
    {
        int end = 0;
        while (end + 1 < bytes.Length)
        {
            if (bytes[end] == 0 && bytes[end + 1] == 0)
                break;
            end += 2;
        }
        return Encoding.Unicode.GetString(bytes[..end]);
    }

    private bool TryGetPlayerId(out long playerId)
    {
        if (!long.TryParse(_playerIdText.Text, out playerId))
        {
            MessageBox.Show("Player ID는 64비트 정수여야 합니다.");
            return false;
        }
        return true;
    }

    private void AppendLog(string message)
    {
        BeginInvokeIfPossible(() =>
        {
            if (_chatLog.IsDisposed)
                return;

            _chatLog.AppendText($"[{DateTime.Now:HH:mm:ss}] {message}{Environment.NewLine}");
            _chatLog.SelectionStart = _chatLog.TextLength;
            _chatLog.ScrollToCaret();
        });
    }

    private void BeginInvokeIfPossible(Action action)
    {
        if (IsDisposed || Disposing)
            return;

        if (InvokeRequired)
        {
            try { BeginInvoke(action); }
            catch (InvalidOperationException) { }
        }
        else
        {
            action();
        }
    }

    private void UpdateControls()
    {
        bool connected = _client?.Connected == true;
        _connectButton.Text = connected ? "연결 해제" : "연결";
        _connectButton.Enabled = true;

        _loginButton.Enabled = connected;
        _sectorButton.Enabled = connected;
        _sendButton.Enabled = connected;
        _ipText.Enabled = !connected;
        _portText.Enabled = !connected;
    }

    private void CleanupConnection()
    {
        if (_closing)
            return;

        try { _receiveCts?.Cancel(); } catch { }
        try { _stream?.Close(); } catch { }
        try { _client?.Close(); } catch { }

        _receiveCts?.Dispose();
        _receiveCts = null;
        _stream = null;
        _client = null;
    }
}
