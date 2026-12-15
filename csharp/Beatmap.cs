using System;
using System.IO;
using Microsoft.Win32.SafeHandles;

namespace Pppp {
    internal sealed class BeatmapHandle : SafeHandleZeroOrMinusOneIsInvalid {
        internal BeatmapHandle(IntPtr handle)
            : base(true) {
            SetHandle(handle);
        }

        protected override unsafe bool ReleaseHandle() {
            Native.Pppp_Beatmap_Destroy((PpppBeatmap*)handle);

            return true;
        }
    }

    /// <summary>A parsed beatmap.</summary>
    public sealed unsafe class Beatmap : IDisposable {
        private readonly BeatmapHandle handle;
        private readonly PpppNativeBeatmap native;

        private Beatmap(PpppNativeBeatmap native) {
            this.native = native;
            handle = new BeatmapHandle((IntPtr)native.handle);
        }

        internal PpppBeatmap* Map {
            get {
                CheckOpen();
                return native.handle;
            }
        }

        private void CheckOpen() {
            if (handle.IsClosed) {
                throw new ObjectDisposedException("Beatmap");
            }
        }

        /// <summary>Parse a beatmap from a .osu file.</summary>
        public static Beatmap FromFile(string path, Client client = Client.Lazer) {
            if (path == null) {
                throw new ArgumentNullException("path");
            }

            return FromBytes(File.ReadAllBytes(path), client);
        }

        /// <summary>Parse a beatmap from the bytes of a .osu file.</summary>
        public static Beatmap FromBytes(byte[] data, Client client = Client.Lazer) {
            if (data == null) {
                throw new ArgumentNullException("data");
            }

            PpppNativeBeatmap native;
            PpppErrorCode status;

            if (data.Length == 0) {
                byte dummy = 0;
                status = Native.Pppp_Beatmap_CreateFromBytes(&dummy, UIntPtr.Zero, (PpppClient)client, &native);
            } else {
                fixed (byte* bytes = data) {
                    status = Native.Pppp_Beatmap_CreateFromBytes(bytes, new UIntPtr((ulong)data.Length),
                                                                 (PpppClient)client, &native);
                }
            }

            Native.CheckBeatmap(status);

            return new Beatmap(native);
        }

        /// <summary>Parse a beatmap from the text of a .osu file.</summary>
        public static Beatmap FromText(string text, Client client = Client.Lazer) {
            if (text == null) {
                throw new ArgumentNullException("text");
            }

            PpppNativeBeatmap native;
            byte[] bytes = Native.Utf8(text);
            PpppErrorCode status;

            fixed (byte* buffer = bytes) {
                status = Native.Pppp_Beatmap_CreateFromText((sbyte*)buffer, (PpppClient)client, &native);
            }

            Native.CheckBeatmap(status);

            return new Beatmap(native);
        }

        /// <summary>The beatmap title.</summary>
        public string Title {
            get {
                string value = Native.ReadString(Native.Pppp_Beatmap_GetTitle, Map);
                GC.KeepAlive(this);

                return value;
            }
        }

        /// <summary>The beatmap artist.</summary>
        public string Artist {
            get {
                string value = Native.ReadString(Native.Pppp_Beatmap_GetArtist, Map);
                GC.KeepAlive(this);

                return value;
            }
        }

        /// <summary>The beatmap difficulty name.</summary>
        public string Version {
            get {
                string value = Native.ReadString(Native.Pppp_Beatmap_GetVersion, Map);
                GC.KeepAlive(this);

                return value;
            }
        }

        /// <summary>The beatmap's online ID.</summary>
        public long BeatmapId {
            get {
                CheckOpen();

                return native.beatmap_id;
            }
        }

        /// <summary>The .osu file format version.</summary>
        public int FormatVersion {
            get {
                CheckOpen();

                return native.format_version;
            }
        }

        /// <summary>The beatmap's ruleset ID.</summary>
        public int Mode {
            get {
                CheckOpen();

                return native.ruleset_id;
            }
        }

        /// <summary>The beatmap's stack leniency.</summary>
        public double StackLeniency {
            get {
                CheckOpen();

                return native.stack_leniency;
            }
        }

        /// <summary>The beatmap's difficulty settings.</summary>
        public BeatmapDifficulty Difficulty {
            get {
                CheckOpen();

                return new BeatmapDifficulty(native.drain_rate, native.circle_size, native.overall_difficulty,
                                              native.approach_rate, native.slider_multiplier,
                                              native.slider_tick_rate);
            }
        }

        /// <summary>Default key count when converting a standard beatmap to mania.</summary>
        public int DefaultManiaKeyCount {
            get {
                int columns = 0;
                Native.Check(Native.Pppp_Beatmap_GetDefaultManiaKeyCount(Map, &columns));
                GC.KeepAlive(this);

                return columns;
            }
        }

        /// <summary>Releases the beatmap.</summary>
        public void Dispose() {
            handle.Dispose();
        }
    }
}
