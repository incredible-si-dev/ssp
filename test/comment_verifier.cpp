#ifdef SSP_USE_SINGLE_HEADER
#include "../ssp.hpp"
#else
#include "ss/parser.hpp"
#endif

#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error{message};
    }
}

void test_multiple_markers_and_header_mapping() {
    const std::string csv =
        "# preamble one\n"
        "; preamble two\n"
        "name,value\n"
        "# record comment\n"
        "alpha,1\n"
        "; another comment\n"
        "beta,2\n";

    ss::parser<ss::comment<'#', ';'>> parser{csv.data(), csv.size()};
    require(parser.header() == std::vector<std::string>{"name", "value"},
            "header must be the first non-comment line");
    require(parser.line() == 2, "line() must count skipped physical lines");
    require(parser.position() == csv.find("name"),
            "position() must include bytes from skipped preamble comments");
    require(parser.field_exists("name"), "field_exists must use the non-comment header");
    require(!parser.field_exists("missing"), "unknown header field must remain absent");
    parser.use_fields("name", "value");
    require(parser.line() == 4, "use_fields must advance past the header and comment");
    require(parser.position() == csv.find("alpha"),
            "position() must include bytes from comments between records");
    require(parser.get_next<std::string, int>() ==
                std::tuple<std::string, int>{"alpha", 1},
            "first data row mismatch");
    require(parser.get_next<std::string, int>() ==
                std::tuple<std::string, int>{"beta", 2},
            "second data row mismatch");
    require(parser.eof(), "parser should reach EOF");

    const std::string remap_csv =
        "# preamble\n"
        "Int,String\n"
        "1,one\n"
        "2,two\n";
    ss::parser<ss::comment<'#'>> remap{remap_csv.data(), remap_csv.size()};
    remap.use_fields("Int");
    require(remap.get_next<int>() == 1, "initial field mapping mismatch");
    remap.use_fields("String");
    require(remap.get_next<std::string>() == "two",
            "changing fields must not skip the next record");
    require(remap.eof(), "remapped parser should reach EOF");
}

void test_string_error_physical_line() {
    const std::string csv =
        "# preamble\n"
        "; preamble\n"
        "name,value\n"
        "# record comment\n"
        "alpha,not-an-integer\n";

    ss::parser<ss::comment<'#', ';'>, ss::string_error> parser{
        csv.data(), csv.size()};
    parser.use_fields("name", "value");
    std::ignore = parser.get_next<std::string, int>();
    require(!parser.valid(), "invalid integer conversion should fail");
    require(parser.error_msg().find("5:") != std::string::npos,
            "conversion error must report the physical line number");
}


void test_syntax_error_physical_line() {
    const std::string csv =
        "name\n"
        "# skipped physical line\n"
        "\"unterminated";

    ss::parser<ss::comment<'#'>, ss::quote<'"'>, ss::multiline,
               ss::string_error>
        parser{csv.data(), csv.size()};
    require(parser.ignore_next(), "unterminated record missing");
    std::ignore = parser.get_next<std::string>();
    require(!parser.valid(), "unterminated quote should be reported");
    require(parser.error_msg().find("3:") != std::string::npos,
            "syntax error must report the physical line number");
}

void test_multiline_and_trim_semantics() {
    const std::string multiline =
        "name,value\n"
        "alpha,\"first line\n"
        "# this is part of the quoted field\"\n";
    ss::parser<ss::comment<'#'>, ss::quote<'"'>, ss::multiline> quoted{
        multiline.data(), multiline.size()};
    require(quoted.ignore_next(), "quoted data row missing");
    require(quoted.get_next<std::string, std::string>() ==
                std::tuple<std::string, std::string>{
                    "alpha", "first line\n# this is part of the quoted field"},
            "comment-looking multiline continuation must remain data");

    const std::string indented =
        "name\n"
        "  # this is data\n"
        "# this is a comment\n";
    ss::parser<ss::comment<'#'>, ss::trim<' '>> trimmed{indented.data(),
                                                         indented.size()};
    require(trimmed.ignore_next(), "indented marker row should be data");
    require(trimmed.get_next<std::string>() == "# this is data",
            "trim must not affect comment detection");
    require(trimmed.eof(), "comment after data should be skipped");
}

void test_ignore_header_file_input() {
    const std::string path = "ssp_comment_verifier.csv";
    {
        std::ofstream out{path, std::ios::binary};
        out << "# preamble\r\nname,value\r\n# skipped\r\nlast,7";
    }

    {
        ss::parser<ss::comment<'#'>, ss::ignore_header> parser{path};
        require(parser.get_next<std::string, int>() ==
                    std::tuple<std::string, int>{"last", 7},
                "ignore_header must skip the first non-comment line");
        require(parser.eof(), "file parser should reach EOF");
    }
    std::remove(path.c_str());
}


void test_blank_records_and_physical_offsets() {
    const std::string csv =
        "# before\n"
        "name\n"
        "# between\n"
        "value\n";
    ss::parser<ss::comment<'#'>> parser{csv.data(), csv.size()};
    require(parser.line() == 1, "line() must include comments before header");
    require(parser.position() == csv.find("name"),
            "position() must include bytes from skipped comments");
    require(parser.ignore_next(), "data row missing");
    require(parser.line() == 3, "line() must include inter-record comments");
    require(parser.position() == csv.find("value"),
            "position() must point to the physical data row");

    const std::string blank = "name\n\n# comment\nvalue\n";
    ss::parser<ss::comment<'#'>> preserve_blank{blank.data(), blank.size()};
    require(preserve_blank.ignore_next(), "blank record should be retained");
    require(preserve_blank.get_next<std::string>().empty(),
            "blank records must remain data without ignore_empty");
    require(preserve_blank.get_next<std::string>() == "value",
            "record after comment mismatch");

    const std::string trailing = "name\n# trailing comment without newline";
    ss::parser<ss::comment<'#'>> trailing_comment{trailing.data(),
                                                  trailing.size()};
    require(!trailing_comment.ignore_next(),
            "ignore_next must return false after trailing comments reach EOF");
    require(trailing_comment.eof(), "EOF state must update after skipped comments");
}

void test_empty_lines_final_comment_and_delimiter_conflict() {
    const std::string csv =
        "name,value\r\n"
        "\r\n"
        "# comment\r\n"
        "last,7\r\n"
        "\r\n"
        "; final comment without newline";
    ss::parser<ss::comment<'#', ';'>, ss::ignore_empty> parser{
        csv.data(), csv.size()};
    require(parser.ignore_next(), "data row missing after blank/comment lines");
    require(parser.get_next<std::string, int>() ==
                std::tuple<std::string, int>{"last", 7},
            "last record mismatch");
    require(parser.eof(), "final comment without newline should be skipped");

    const std::string collision = "a;b\n1;2\n";
    bool threw = false;
    try {
        ss::parser<ss::comment<';'>> invalid{collision.data(),
                                             collision.size(), ";"};
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    require(threw, "comment marker colliding with delimiter must be rejected");
}

}  // namespace

int main() {
    test_multiple_markers_and_header_mapping();
    test_string_error_physical_line();
    test_syntax_error_physical_line();
    test_multiline_and_trim_semantics();
    test_ignore_header_file_input();
    test_blank_records_and_physical_offsets();
    test_empty_lines_final_comment_and_delimiter_conflict();
}
