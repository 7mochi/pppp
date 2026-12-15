namespace Pppp {
    /// <summary>Strain series for one ruleset.</summary>
    public abstract class Strains {
        private readonly double startTime;
        private readonly double sectionLength;

        internal Strains(double startTime, double sectionLength) {
            this.startTime = startTime;
            this.sectionLength = sectionLength;
        }

        /// <summary>The ruleset these strains belong to.</summary>
        public abstract Ruleset Ruleset { get; }

        /// <summary>The start time of the strain series.</summary>
        public double StartTime {
            get { return startTime; }
        }

        /// <summary>Time between two strains in ms.</summary>
        public double SectionLength {
            get { return sectionLength; }
        }
    }

    /// <summary>The result of calculating the strains on an osu! map. Suitable to plot the difficulty of a map over time.</summary>
    public sealed class OsuStrains : Strains {
        private readonly double[] aim;
        private readonly double[] aimNoSliders;
        private readonly double[] speed;
        private readonly double[] reading;
        private readonly double[] flashlight;

        internal OsuStrains(double startTime, double sectionLength, double[] aim, double[] aimNoSliders,
                            double[] speed, double[] reading, double[] flashlight)
            : base(startTime, sectionLength) {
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
        public double[] Aim {
            get { return aim; }
        }

        /// <summary>Strain peaks of the aim skill without sliders.</summary>
        public double[] AimNoSliders {
            get { return aimNoSliders; }
        }

        /// <summary>Strain peaks of the speed skill.</summary>
        public double[] Speed {
            get { return speed; }
        }

        /// <summary>Strain peaks of the reading skill.</summary>
        public double[] Reading {
            get { return reading; }
        }

        /// <summary>Strain peaks of the flashlight skill.</summary>
        public double[] Flashlight {
            get { return flashlight; }
        }
    }

    /// <summary>The result of calculating the strains on an osu!taiko map. Suitable to plot the difficulty of a map over time.</summary>
    public sealed class TaikoStrains : Strains {
        private readonly double[] colour;
        private readonly double[] reading;
        private readonly double[] rhythm;
        private readonly double[] stamina;
        private readonly double[] singleColourStamina;

        internal TaikoStrains(double startTime, double sectionLength, double[] colour, double[] reading,
                              double[] rhythm, double[] stamina, double[] singleColourStamina)
            : base(startTime, sectionLength) {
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
        public double[] Colour {
            get { return colour; }
        }

        /// <summary>Strain peaks of the reading skill.</summary>
        public double[] Reading {
            get { return reading; }
        }

        /// <summary>Strain peaks of the rhythm skill.</summary>
        public double[] Rhythm {
            get { return rhythm; }
        }

        /// <summary>Strain peaks of the stamina skill.</summary>
        public double[] Stamina {
            get { return stamina; }
        }

        /// <summary>Strain peaks of the single color stamina skill.</summary>
        public double[] SingleColourStamina {
            get { return singleColourStamina; }
        }
    }

    /// <summary>The result of calculating the strains on an osu!catch map. Suitable to plot the difficulty of a map over time.</summary>
    public sealed class CatchStrains : Strains {
        private readonly double[] movement;

        internal CatchStrains(double startTime, double sectionLength, double[] movement)
            : base(startTime, sectionLength) {
            this.movement = movement;
        }

        /// <inheritdoc/>
        public override Ruleset Ruleset {
            get { return Ruleset.Catch; }
        }

        /// <summary>Strain peaks of the movement skill.</summary>
        public double[] Movement {
            get { return movement; }
        }
    }

    /// <summary>The result of calculating the strains on an osu!mania map. Suitable to plot the difficulty of a map over time.</summary>
    public sealed class ManiaStrains : Strains {
        private readonly double[] strain;

        internal ManiaStrains(double startTime, double sectionLength, double[] strain)
            : base(startTime, sectionLength) {
            this.strain = strain;
        }

        /// <inheritdoc/>
        public override Ruleset Ruleset {
            get { return Ruleset.Mania; }
        }

        /// <summary>Strain peaks of the strain skill.</summary>
        public double[] Strain {
            get { return strain; }
        }
    }
}
