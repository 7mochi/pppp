using Xunit;

namespace Pppp.Tests {
    internal static class Assertions {
        internal const double Tolerance = 1e-6;

        internal static void Close(double expected, double actual) {
            Assert.Equal(expected, actual, Tolerance);
        }
    }
}
