namespace Pppp {
    /// <summary>A strain peak produced by a skill.</summary>
    public readonly struct StrainPeak {
        private readonly double value;
        private readonly double sectionLength;

        internal StrainPeak(double value, double sectionLength) {
            this.value = value;
            this.sectionLength = sectionLength;
        }

        /// <summary>The strain value of this peak.</summary>
        public double Value {
            get { return value; }
        }

        /// <summary>The length of the strain section in ms.</summary>
        public double SectionLength {
            get { return sectionLength; }
        }
    }

    /// <summary>Strain series for one ruleset.</summary>
    public abstract class Strains {
        /// <summary>The ruleset these strains belong to.</summary>
        public abstract Ruleset Ruleset { get; }
    }

    /// <summary>The result of calculating the strains on an osu! map.</summary>
    public sealed class OsuStrains : Strains {
        private readonly StrainPeak[] aim;
        private readonly StrainPeak[] aimNoSliders;
        private readonly StrainPeak[] speed;
        private readonly StrainPeak[] reading;
        private readonly StrainPeak[] flashlight;

        internal OsuStrains(StrainPeak[] aim, StrainPeak[] aimNoSliders, StrainPeak[] speed,
                            StrainPeak[] reading, StrainPeak[] flashlight) {
            this.aim = aim;
            this.aimNoSliders = aimNoSliders;
            this.speed = speed;
            this.reading = reading;
            this.flashlight = flashlight;
        }

        /// <inheritdoc/>
        public override Ruleset Ruleset {
            get { return Ruleset.Osu; }
        }

        /// <summary>Strain peaks of the aim skill.</summary>
        public StrainPeak[] Aim {
            get { return aim; }
        }

        /// <summary>Strain peaks of the aim skill without sliders.</summary>
        public StrainPeak[] AimNoSliders {
            get { return aimNoSliders; }
        }

        /// <summary>Strain peaks of the speed skill.</summary>
        public StrainPeak[] Speed {
            get { return speed; }
        }

        /// <summary>Strain peaks of the reading skill.</summary>
        public StrainPeak[] Reading {
            get { return reading; }
        }

        /// <summary>Strain peaks of the flashlight skill.</summary>
        public StrainPeak[] Flashlight {
            get { return flashlight; }
        }
    }

    /// <summary>The result of calculating the strains on an osu!taiko map.</summary>
    public sealed class TaikoStrains : Strains {
        private readonly StrainPeak[] colour;
        private readonly StrainPeak[] reading;
        private readonly StrainPeak[] rhythm;
        private readonly StrainPeak[] stamina;
        private readonly StrainPeak[] singleColourStamina;

        internal TaikoStrains(StrainPeak[] colour, StrainPeak[] reading, StrainPeak[] rhythm,
                              StrainPeak[] stamina, StrainPeak[] singleColourStamina) {
            this.colour = colour;
            this.reading = reading;
            this.rhythm = rhythm;
            this.stamina = stamina;
            this.singleColourStamina = singleColourStamina;
        }

        /// <inheritdoc/>
        public override Ruleset Ruleset {
            get { return Ruleset.Taiko; }
        }

        /// <summary>Strain peaks of the color skill.</summary>
        public StrainPeak[] Colour {
            get { return colour; }
        }

        /// <summary>Strain peaks of the reading skill.</summary>
        public StrainPeak[] Reading {
            get { return reading; }
        }

        /// <summary>Strain peaks of the rhythm skill.</summary>
        public StrainPeak[] Rhythm {
            get { return rhythm; }
        }

        /// <summary>Strain peaks of the stamina skill.</summary>
        public StrainPeak[] Stamina {
            get { return stamina; }
        }

        /// <summary>Strain peaks of the single color stamina skill.</summary>
        public StrainPeak[] SingleColourStamina {
            get { return singleColourStamina; }
        }
    }

    /// <summary>The result of calculating the strains on an osu!catch map.</summary>
    public sealed class CatchStrains : Strains {
        private readonly StrainPeak[] movement;

        internal CatchStrains(StrainPeak[] movement) {
            this.movement = movement;
        }

        /// <inheritdoc/>
        public override Ruleset Ruleset {
            get { return Ruleset.Catch; }
        }

        /// <summary>Strain peaks of the movement skill.</summary>
        public StrainPeak[] Movement {
            get { return movement; }
        }
    }

    /// <summary>The result of calculating the strains on an osu!mania map.</summary>
    public sealed class ManiaStrains : Strains {
        private readonly StrainPeak[] strain;

        internal ManiaStrains(StrainPeak[] strain) {
            this.strain = strain;
        }

        /// <inheritdoc/>
        public override Ruleset Ruleset {
            get { return Ruleset.Mania; }
        }

        /// <summary>Strain peaks of the strain skill.</summary>
        public StrainPeak[] Strain {
            get { return strain; }
        }
    }
}
