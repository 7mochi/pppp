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
                Assertions.Close(6.004027372552197, stars[0]);
                Assertions.Close(6.308336834596954, stars[1]);
                Assertions.Close(7.036258413665859, stars[2]);
                Assertions.Close(7.47402836368438, stars[3]);
            }
        }

        [Fact]
        public void OsuRateVisibilityStars() {
            using (Beatmap beatmap = Beatmap.FromFile(TestResources.MapPath("shared/2785319.osu"))) {
                double[] stars = new double[12];
                new Difficulty().CalculateOsuRateVisibilityStarRatings(beatmap, 0, stars, 0);
                Assertions.Close(6.004027372552197, stars[0]);
                Assertions.Close(8.762958976840826, stars[4]);
                Assertions.Close(4.698100146276796, stars[8]);
            }
        }

        [Fact]
        public void ManiaRateStars() {
            using (Beatmap beatmap = Beatmap.FromFile(TestResources.MapPath("shared/1638954.osu"))) {
                double[] stars = new double[3];
                new Difficulty().CalculateManiaRateStarRatings(beatmap, 0, stars, 0);
                Assertions.Close(3.358304846842773, stars[0]);
                Assertions.Close(4.6072892053157295, stars[1]);
                Assertions.Close(2.704055491145084, stars[2]);
            }
        }

        [Fact]
        public void TaikoGroupStars() {
            using (Beatmap beatmap = Beatmap.FromFile(TestResources.MapPath("shared/1028484.osu"))) {
                double[] stars = new double[9];
                new Difficulty().CalculateTaikoModGroupStarRatings(beatmap, stars, 0);
                Assertions.Close(2.9144215641617333, stars[0]);
                Assertions.Close(4.051329399964723, stars[1]);
                Assertions.Close(2.3460829873688636, stars[2]);
            }
        }

        [Fact]
        public void CatchGroupStars() {
            using (Beatmap beatmap = Beatmap.FromFile(TestResources.MapPath("shared/2118524.osu"))) {
                double[] stars = new double[9];
                new Difficulty().CalculateCatchModGroupStarRatings(beatmap, stars, 0);
                Assertions.Close(3.2340182503279706, stars[0]);
                Assertions.Close(4.6192881825873275, stars[1]);
                Assertions.Close(2.5302148320272413, stars[2]);
            }
        }
    }
}
