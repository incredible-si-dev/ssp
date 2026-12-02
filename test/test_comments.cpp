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
        out << "# comment\nname,value\nfirst,1\n# skipped\nsecond,2\n";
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


TEST_CASE("multiple comment markers are supported") {
    const std::string csv =
        "# first comment\n"
        "; second comment\n"
        "name,value\n"
        "# row comment\n"
        "alpha,1\n"
        "; another row comment\n"
        "beta,2\n";

    ss::parser<ss::comment<'#', ';'>> parser{csv.data(), csv.size()};
    CHECK((parser.header() == std::vector<std::string>{"name", "value"}));
    CHECK(parser.ignore_next());
    CHECK((parser.get_next<std::string, int>() ==
           std::tuple<std::string, int>{"alpha", 1}));
    CHECK((parser.get_next<std::string, int>() ==
           std::tuple<std::string, int>{"beta", 2}));
    CHECK(parser.eof());
}

TEST_CASE("header selection and errors retain physical line numbers") {
    const std::string csv =
        "# preamble one\n"
        "; preamble two\n"
        "name,value\n"
        "# record comment\n"
        "alpha,not-an-integer\n";

    ss::parser<ss::comment<'#', ';'>, ss::string_error> parser{
        csv.data(), csv.size()};
    CHECK(parser.line() == 2);
    parser.use_fields("name", "value");
    CHECK_FALSE(parser.eof());
    std::ignore = parser.get_next<std::string, int>();
    CHECK_FALSE(parser.valid());
    CHECK(parser.error_msg().find("5:") != std::string::npos);
}

TEST_CASE("trim does not turn an indented marker into a comment") {
    const std::string csv =
        "name\n"
        "  # this is data\n"
        "# this is a comment\n";

    ss::parser<ss::comment<'#'>, ss::trim<' '>> parser{csv.data(),
                                                        csv.size()};
    CHECK(parser.ignore_next());
    CHECK(parser.get_next<std::string>() == "# this is data");
    CHECK(parser.eof());
}

TEST_CASE("ignore_empty and a final comment without newline work together") {
    const std::string csv =
        "name,value\n"
        "\n"
        "# comment one\n"
        "alpha,1\n"
        "\n"
        "; final comment without newline";

    ss::parser<ss::comment<'#', ';'>, ss::ignore_empty> parser{
        csv.data(), csv.size()};
    CHECK(parser.ignore_next());
    CHECK((parser.get_next<std::string, int>() ==
           std::tuple<std::string, int>{"alpha", 1}));
    CHECK(parser.eof());
}


TEST_CASE("comment markers cannot overlap the runtime delimiter") {
    const std::string csv = "a;b\\n1;2\\n";
    CHECK_THROWS_AS(
        ([&] {
            ss::parser<ss::comment<';'>> parser{csv.data(), csv.size(), ";"};
        }()),
        std::invalid_argument);
}


TEST_CASE("empty lines remain records unless ignore_empty is enabled") {
    const std::string csv = "name\\n\\n# comment\\nvalue\\n";
    ss::parser<ss::comment<'#'>> parser{csv.data(), csv.size()};
    CHECK(parser.ignore_next());
    CHECK(parser.get_next<std::string>().empty());
    CHECK(parser.get_next<std::string>() == "value");
    CHECK(parser.eof());
}

TEST_CASE("line and position count skipped physical comment lines") {
    const std::string csv =
        "# before\\n"
        "name\\n"
        "# between\\n"
        "value\\n";
    ss::parser<ss::comment<'#'>> parser{csv.data(), csv.size()};
    CHECK(parser.line() == 1);
    CHECK(parser.position() == csv.find("name"));
    CHECK(parser.ignore_next());
    CHECK(parser.line() == 3);
    CHECK(parser.position() == csv.find("value"));
}


TEST_CASE("use_fields skips only the pending header, not later records") {
    const std::string csv =
        "# preamble\\n"
        "Int,String\\n"
        "1,one\\n"
        "2,two\\n";
    ss::parser<ss::comment<'#'>> parser{csv.data(), csv.size()};
    parser.use_fields("Int");
    CHECK(parser.get_next<int>() == 1);
    parser.use_fields("String");
    CHECK(parser.get_next<std::string>() == "two");
    CHECK(parser.eof());
}

TEST_CASE("without the comment option, marker-prefixed rows remain ordinary data") {
    const std::string csv = "#ordinary\nvalue\n";
    ss::parser parser{csv.data(), csv.size()};
    CHECK(parser.header() == std::vector<std::string>{"#ordinary"});
    CHECK(parser.ignore_next());
    CHECK(parser.get_next<std::string>() == "value");
    CHECK(parser.eof());
}
