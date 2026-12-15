namespace Pppp {
    /// <summary>Returns the instruction-set implementation selected at runtime.</summary>
    public static unsafe class Backend {
        /// <summary>The instruction-set implementation used by the parser.</summary>
        public static string Parser {
            get { return Native.Utf8String(Native.Pppp_ParserBackend()); }
        }

        /// <summary>The instruction-set implementation used by difficulty math.</summary>
        public static string Math {
            get { return Native.Utf8String(Native.Pppp_MathBackend()); }
        }
    }
}
