#include "pppp/utils/csharp/linq.h"

#include <doctest.h>
#include <ostream> // IWYU pragma: keep
#include <vector>

namespace pppp { namespace test {
    TEST_CASE("to_list returns the sequence on each call") {
        std::vector<double> source;
        source.push_back(1.0);
        source.push_back(2.0);
        source.push_back(3.0);

        pppp::utils::Enumerable<double> sequence = pppp::utils::from(source);

        {
            const std::vector<double> first = sequence.to_list();
            CHECK(first.size() == 3u);
        }

        const std::vector<double> second = sequence.to_list();
        CHECK(second.size() == 3u);
        CHECK(second[0] == 1.0);
        CHECK(second[2] == 3.0);
    }

    TEST_CASE("copying a sequence keeps the storage separate") {
        std::vector<double> source;
        source.push_back(2.0);
        source.push_back(1.0);
        source.push_back(3.0);

        pppp::utils::Enumerable<double> original = pppp::utils::from(source);
        const pppp::utils::Enumerable<double> copy = pppp::utils::Enumerable<double>(original);

        CHECK(copy.to_list() == original.to_list());

        copy.take(1).to_list();
        CHECK(original.to_list().size() == 3u);
    }

    TEST_CASE("where selects matching values") {
        std::vector<double> source;
        source.push_back(-1.0);
        source.push_back(2.0);
        source.push_back(-3.0);
        source.push_back(4.0);

        const std::vector<double> values = pppp::utils::from(source).where(pppp::utils::_1 > 0.0).to_list();

        REQUIRE(values.size() == 2u);
        CHECK(values[0] == 2.0);
        CHECK(values[1] == 4.0);
    }

    TEST_CASE("select maps every value") {
        std::vector<double> source;
        source.push_back(1.0);
        source.push_back(2.0);
        source.push_back(3.0);

        const std::vector<double> values = pppp::utils::from(source).select(pppp::utils::_1 - 1.0).to_list();

        REQUIRE(values.size() == 3u);
        CHECK(values[0] == 0.0);
        CHECK(values[1] == 1.0);
        CHECK(values[2] == 2.0);
    }

    TEST_CASE("range and slicing return the expected values") {
        const std::vector<int> range = pppp::utils::range(3, 4).to_list();
        REQUIRE(range.size() == 4u);
        CHECK(range[0] == 3);
        CHECK(range[3] == 6);

        std::vector<double> source;
        source.push_back(1.0);
        source.push_back(2.0);
        source.push_back(3.0);

        const std::vector<double> skipped = pppp::utils::from(source).skip(1).to_list();
        const std::vector<double> taken = pppp::utils::from(source).take(2).to_list();
        const std::vector<double> skipped_last = pppp::utils::from(source).skip_last(1).to_list();
        const std::vector<double> taken_last = pppp::utils::from(source).take_last(2).to_list();

        REQUIRE(skipped.size() == 2u);
        CHECK(skipped[0] == 2.0);
        CHECK(skipped[1] == 3.0);
        REQUIRE(taken.size() == 2u);
        CHECK(taken[0] == 1.0);
        CHECK(taken[1] == 2.0);
        REQUIRE(skipped_last.size() == 2u);
        CHECK(skipped_last[0] == 1.0);
        CHECK(skipped_last[1] == 2.0);
        REQUIRE(taken_last.size() == 2u);
        CHECK(taken_last[0] == 2.0);
        CHECK(taken_last[1] == 3.0);

        const std::vector<double> appended = pppp::utils::from(source).append(4.0).to_list();
        std::vector<double> extra;
        extra.push_back(4.0);
        extra.push_back(5.0);
        const std::vector<double> concatenated = pppp::utils::from(source).concat(extra).to_list();

        REQUIRE(appended.size() == 4u);
        CHECK(appended[3] == 4.0);
        REQUIRE(concatenated.size() == 5u);
        CHECK(concatenated[4] == 5.0);
    }

    TEST_CASE("aggregates and accessors return the expected values") {
        std::vector<double> source;
        source.push_back(1.0);
        source.push_back(2.0);
        source.push_back(3.0);

        CHECK(pppp::utils::from(source).any());
        CHECK(pppp::utils::from(source).any(pppp::utils::_1 > 2.0));
        CHECK(pppp::utils::from(source).count() == 3);
        CHECK(pppp::utils::from(source).count(pppp::utils::_1 > 1.0) == 2);
        CHECK(pppp::utils::from(source).element_at(1) == 2.0);
        CHECK(pppp::utils::from(source).element_at_or_default(5) == 0.0);
        CHECK(pppp::utils::from(source).first() == 1.0);
        CHECK(pppp::utils::from(source).first(pppp::utils::_1 > 1.0) == 2.0);
        CHECK(pppp::utils::from(source).last() == 3.0);
        CHECK(pppp::utils::from(source).first_or_default() == 1.0);
        CHECK(pppp::utils::from(source).last_or_default() == 3.0);
        CHECK(pppp::utils::from(source).sum() == 6.0);
        CHECK(pppp::utils::from(source).sum(pppp::utils::_1 - 1.0) == 3.0);
        CHECK(pppp::utils::from(source).average() == 2.0);
        CHECK(pppp::utils::from(source).max() == 3.0);
        CHECK(pppp::utils::from(source).max(pppp::utils::_1 - 1.0) == 2.0);
        CHECK(pppp::utils::from(source).min_by(pppp::utils::_1) == 1.0);
    }

    TEST_CASE("order_by, order_descending and distinct return the expected values") {
        std::vector<double> source;
        source.push_back(3.0);
        source.push_back(1.0);
        source.push_back(3.0);
        source.push_back(2.0);

        const std::vector<double> distinct = pppp::utils::from(source).distinct().to_list();
        const std::vector<double> ordered = pppp::utils::from(source).order_by(pppp::utils::_1).to_list();
        const std::vector<double> descending =
            pppp::utils::from(source).order_by_descending(pppp::utils::_1).to_list();
        const std::vector<double> plain_descending = pppp::utils::from(source).order_descending().to_list();

        REQUIRE(distinct.size() == 3u);
        CHECK(distinct[0] == 3.0);
        CHECK(distinct[1] == 1.0);
        CHECK(distinct[2] == 2.0);

        REQUIRE(ordered.size() == 4u);
        CHECK(ordered[0] == 1.0);
        CHECK(ordered[1] == 2.0);
        CHECK(ordered[2] == 3.0);
        CHECK(ordered[3] == 3.0);

        REQUIRE(descending.size() == 4u);
        CHECK(descending[0] == 3.0);
        CHECK(descending[1] == 3.0);
        CHECK(descending[2] == 2.0);
        CHECK(descending[3] == 1.0);
        CHECK(plain_descending == descending);
    }

    TEST_CASE("group_by groups values by key") {
        std::vector<double> source;
        source.push_back(3.0);
        source.push_back(1.0);
        source.push_back(3.0);
        source.push_back(2.0);

        const std::vector<pppp::utils::Grouping<bool, double> > groups =
            pppp::utils::from(source).group_by(pppp::utils::_1 > 2.0).to_list();

        REQUIRE(groups.size() == 2u);
        CHECK(groups[0].key == true);
        REQUIRE(groups[0].elements.size() == 2u);
        CHECK(groups[0].elements[0] == 3.0);
        CHECK(groups[0].elements[1] == 3.0);
        CHECK(groups[1].key == false);
        REQUIRE(groups[1].elements.size() == 2u);
        CHECK(groups[1].elements[0] == 1.0);
        CHECK(groups[1].elements[1] == 2.0);
    }
}} // namespace pppp::test
