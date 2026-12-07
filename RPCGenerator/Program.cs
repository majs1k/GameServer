namespace PacketGenerator
{
    internal class Program
    {
        static void Main(string[] args)
        {
            var rpcFile = "chatidl.txt";
            RpcGenerator.Generate(rpcFile);
        }
    }
}
