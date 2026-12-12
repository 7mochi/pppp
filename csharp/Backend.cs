namespace Pppp {
    public static unsafe class Backend {
        public static string Parser {
            get { return Native.Utf8String(Native.Pppp_ParserBackend()); }
        }

        public static string Math {
            get { return Native.Utf8String(Native.Pppp_MathBackend()); }
        }
    }
}
