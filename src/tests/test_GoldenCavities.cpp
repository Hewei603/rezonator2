#include "../core/Math.h"
#include "../math/AbcdCalculator.h"
#include "testing/OriTestBase.h"

namespace Z {
namespace Tests {
namespace GoldenCavitiesTests {

TEST_METHOD(plane_concave_1064nm__stable_and_expected_beam)
{
    // Reference cavity: flat mirror + concave mirror (R=200 mm), cavity length L=100 mm, lambda=1064 nm.
    // Round-trip matrix for this cavity:
    // M = [1 - 2L/R, 2L(1 - L/R); -2/R, 1 - 2L/R]
    const double R = (200_mm).toSi();
    const double L = (100_mm).toSi();
    const double lambda = (1064_nm).toSi();

    Z::Matrix m(
        1.0 - 2.0 * L / R,
        2.0 * L * (1.0 - L / R),
        -2.0 / R,
        1.0 - 2.0 * L / R);

    const double p = (m.A.real() + m.D.real()) / 2.0;
    ASSERT_IS_TRUE(p >= -1.0 && p <= 1.0)

    AbcdCalculator calc(lambda);
    const double beamRadius = calc.beamRadius(m, 1.0);
    const double halfAngle = calc.halfAngle(m, 1.0);

    ASSERT_IS_TRUE(!std::isnan(beamRadius))
    ASSERT_IS_TRUE(!std::isnan(halfAngle))

    // Golden values from the analytical matrix above.
    ASSERT_NEAR_DBL(beamRadius, 0.000184041687443, 1e-12)
    ASSERT_NEAR_DBL(halfAngle, 0.000918911290864, 1e-12)
}

TEST_GROUP("GoldenCavities",
    ADD_TEST(plane_concave_1064nm__stable_and_expected_beam)
)

} // namespace GoldenCavitiesTests
} // namespace Tests
} // namespace Z
