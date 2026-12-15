namespace Pppp {
    /// <summary>Reports the loaded pp++ version.</summary>
    public static unsafe class VersionInfo {
        /// <summary>The pp++ version.</summary>
        public static string Current {
            get { return Native.Utf8String(Native.Pppp_Version()); }
        }
    }
}
