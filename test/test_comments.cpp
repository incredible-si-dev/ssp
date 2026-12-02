#include "test_helpers.hpp"
#include "ss/parser.hpp"

#include <cstdio>
#include <fstream>
#include <string>
#include <tuple>
#include <vector>

TEST_CASE("comment lines are skipped before the header and between records") {
    const std::string csv =
        "# file comment\n"
        "name,value\n"
        "# row comment\n"
        "alpha,1\n"
        "# another comment\n"
        "beta,2\n";

    ss::parser<ss::comment<'#'>> parser{csv.data(), csv.size()};
    const std::vector<std::string> expected_header{"name", "value"};
    CHECK(parser.header() == expected_header);
    CHECK(parser.ignore_next());
    CHECK((parser.get_next<std::string, int>() ==
           std::tuple<std::string, int>{"alpha", 1}));
    CHECK((parser.get_next<std::string, int>() ==
           std::tuple<std::string, int>{"beta", 2}));
    CHECK(parser.eof());
}

TEST_CASE("comment markers inside fields and quoted multiline fields are data") {
    const std::string csv =
        "name,value\n"
        "alpha,#literal\n"
        "beta,\"first line\n# second line\"\n";

    ss::parser<ss::comment<'#'>, ss::quote<'"'>, ss::multiline> parser{
        csv.data(), csv.size()};
    CHECK(parser.ignore_next());
    CHECK((parser.get_next<std::string, std::string>() ==
           std::tuple<std::string, std::string>{"alpha", "#literal"}));
    CHECK((parser.get_next<std::string, std::string>() ==
           std::tuple<std::string, std::string>{"beta", "first line\n# second line"}));
    CHECK(parser.eof());
}

TEST_CASE("comment option works with ignore_header and file input") {
    const std::string path = "ssp_comment_test.csv";
    {
        std::ofstream out{path, std::ios::binary};
        out << "# comment\nfirst,1\n# skipped\nsecond,2\n";
    }

    {
        ss::parser<ss::comment<'#'>, ss::ignore_header> parser{path};
        CHECK((parser.get_next<std::string, int>() ==
               std::tuple<std::string, int>{"first", 1}));
        CHECK((parser.get_next<std::string, int>() ==
               std::tuple<std::string, int>{"second", 2}));
        CHECK(parser.eof());
    }
    std::remove(path.c_str());
}

TEST_CASE("comment lines support CRLF and a final record without a newline") {
    const std::string csv = "# comment\r\n#\r\nname,value\r\n# skipped\r\nlast,7";
    ss::parser<ss::comment<'#'>> parser{csv.data(), csv.size()};
    CHECK((parser.header() == std::vector<std::string>{"name", "value"}));
    CHECK(parser.ignore_next());
    CHECK((parser.get_next<std::string, int>() ==
           std::tuple<std::string, int>{"last", 7}));
    CHECK(parser.eof());
}

TEST_CASE("comment-only input reaches EOF cleanly") {
    const std::string csv = "# one\n# two\n# three\n";
    ss::parser<ss::comment<'#'>> parser{csv.data(), csv.size()};
    CHECK(parser.eof());
}

TEST_CASE("without the comment option, marker-prefixed rows remain ordinary data") {
    const std::string csv = "#ordinary\nvalue\n";
    ss::parser parser{csv.data(), csv.size()};
    CHECK(parser.header() == std::vector<std::string>{"#ordinary"});
    CHECK(parser.ignore_next());
    CHECK(parser.get_next<std::string>() == std::tuple<std::string>{"value"});
    CHECK(parser.eof());
}
