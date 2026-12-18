using Pppp;
using Xunit;

namespace Pppp.Tests {
    public sealed class ReuseTests {
        [Fact]
        public void DefaultManiaKeyCount() {
            using (Beatmap beatmap = Beatmap.FromFile(TestResources.MapPath("shared/2785319.osu"))) {
                Assert.Equal(7, beatmap.DefaultManiaKeyCount);
            }
        }

        [Fact]
        public void OsuVisibilityStars() {
            using (Beatmap beatmap = Beatmap.FromFile(TestResources.MapPath("shared/2785319.osu"))) {
                double[] stars = new double[4];
                new Difficulty().CalculateOsuVisibilityStarRatings(beatmap, 0, stars, 0);
                Assertions.Close(5.95257299780345, stars[0]);
                Assertions.Close(6.272409425483769, stars[1]);
                Assertions.Close(6.985258413177837, stars[2]);
                Assertions.Close(7.437156290703704, stars[3]);
            }
        }

        [Fact]
        public void OsuRateVisibilityStars() {
            using (Beatmap beatmap = Beatmap.FromFile(TestResources.MapPath("shared/2785319.osu"))) {
                double[] stars = new double[12];
                new Difficulty().CalculateOsuRateVisibilityStarRatings(beatmap, 0, stars, 0);
                Assertions.Close(5.95257299780345, stars[0]);
                Assertions.Close(8.79882844631428, stars[4]);
                Assertions.Close(4.662334106587767, stars[8]);
            }
        }

        [Fact]
        public void ManiaRateStars() {
            using (Beatmap beatmap = Beatmap.FromFile(TestResources.MapPath("shared/1638954.osu"))) {
                double[] stars = new double[3];
                new Difficulty().CalculateManiaRateStarRatings(beatmap, 0, stars, 0);
                Assertions.Close(3.361466137439337, stars[0]);
                Assertions.Close(4.619659202779308, stars[1]);
                Assertions.Close(2.707905995613052, stars[2]);
            }
        }

        [Fact]
        public void TaikoGroupStars() {
            using (Beatmap beatmap = Beatmap.FromFile(TestResources.MapPath("shared/1028484.osu"))) {
                double[] stars = new double[9];
                new Difficulty().CalculateTaikoModGroupStarRatings(beatmap, stars, 0);
                Assertions.Close(2.9189442537987063, stars[0]);
                Assertions.Close(4.05460631438147, stars[1]);
                Assertions.Close(2.350053535960731, stars[2]);
            }
        }

        [Fact]
        public void CatchGroupStars() {
            using (Beatmap beatmap = Beatmap.FromFile(TestResources.MapPath("shared/2118524.osu"))) {
                double[] stars = new double[9];
                new Difficulty().CalculateCatchModGroupStarRatings(beatmap, stars, 0);
                Assertions.Close(3.313489905012827, stars[0]);
                Assertions.Close(4.535268751066578, stars[1]);
                Assertions.Close(2.681390722378241, stars[2]);
            }
        }
    }
}
