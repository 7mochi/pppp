namespace Pppp {
    /// <summary>A representation of all top-level difficulty settings for a beatmap.</summary>
    public struct BeatmapDifficulty {
        private readonly double drainRate;
        private readonly double circleSize;
        private readonly double overallDifficulty;
        private readonly double approachRate;
        private readonly double sliderMultiplier;
        private readonly double sliderTickRate;

        internal BeatmapDifficulty(double drainRate, double circleSize, double overallDifficulty,
                                   double approachRate, double sliderMultiplier, double sliderTickRate) {
            this.drainRate = drainRate;
            this.circleSize = circleSize;
            this.overallDifficulty = overallDifficulty;
            this.approachRate = approachRate;
            this.sliderMultiplier = sliderMultiplier;
            this.sliderTickRate = sliderTickRate;
        }

        /// <summary>The drain rate of the associated beatmap.</summary>
        public double DrainRate {
            get { return drainRate; }
        }

        /// <summary>The circle size of the associated beatmap.</summary>
        public double CircleSize {
            get { return circleSize; }
        }

        /// <summary>The overall difficulty of the associated beatmap.</summary>
        public double OverallDifficulty {
            get { return overallDifficulty; }
        }

        /// <summary>The approach rate of the associated beatmap.</summary>
        public double ApproachRate {
            get { return approachRate; }
        }

        /// <summary>The base slider velocity of the associated beatmap. This was known as "SliderMultiplier" in the .osu format and stable editor.</summary>
        public double SliderMultiplier {
            get { return sliderMultiplier; }
        }

        /// <summary>The slider tick rate of the associated beatmap.</summary>
        public double SliderTickRate {
            get { return sliderTickRate; }
        }
    }
}
