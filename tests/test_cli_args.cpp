#include <gtest/gtest.h>

#include <sstream>

#include "cli.hpp"
#include "validator.hpp"

using sis::UsageError;

TEST(ParseArgs, NoArgumentsMeansHelp) {
    EXPECT_EQ(sis::parse_args({}).command, "help");
    EXPECT_EQ(sis::parse_args({"--help"}).command, "help");
    EXPECT_EQ(sis::parse_args({"-h"}).command, "help");
}

TEST(ParseArgs, ReadsOptionsWithSpaceAndEquals) {
    const auto p = sis::parse_args(
        {"add", "--id", "1001", "--name=Ali", "--surname", "Yilmaz", "--dept", "CSE", "--email",
         "ali@school.edu"});
    EXPECT_EQ(p.command, "add");
    EXPECT_EQ(p.options.at("id"), "1001");
    EXPECT_EQ(p.options.at("name"), "Ali");
    EXPECT_EQ(p.options.at("email"), "ali@school.edu");
}

TEST(ParseArgs, RejectsBadCommandLines) {
    EXPECT_THROW(sis::parse_args({"explode"}), UsageError);
    EXPECT_THROW(sis::parse_args({"add", "--id"}), UsageError);            // missing value
    EXPECT_THROW(sis::parse_args({"add", "1001"}), UsageError);            // no leading --
    EXPECT_THROW(sis::parse_args({"add", "--color", "red"}), UsageError);  // unknown option
    EXPECT_THROW(sis::parse_args({"get", "--id", "1", "--id", "2"}), UsageError);  // twice
}

TEST(ParseArgs, OnlyHelpSkipsTheDatabase) {
    EXPECT_FALSE(sis::command_needs_database("help"));
    EXPECT_TRUE(sis::command_needs_database("list"));
    EXPECT_TRUE(sis::command_needs_database("init"));
}

TEST(ParseCsv, ReadsRowsAndSkipsHeader) {
    std::istringstream in(
        "id,name,surname,department,email\n"
        "1,Ali,Yilmaz,CSE,ali@school.edu\r\n"
        "\n"
        "2,\"Ayse\",\"Kaya\",EEE,ayse@school.edu\n");
    const auto rows = sis::parse_csv(in);
    ASSERT_EQ(rows.size(), 2u);
    EXPECT_EQ(rows[0].id, 1);
    EXPECT_EQ(rows[1].name, "Ayse");
    EXPECT_EQ(rows[1].department, "EEE");
}

TEST(ParseCsv, ReportsTheBadLine) {
    std::istringstream in("1,Ali,Yilmaz,CSE,ali@school.edu\n2,Bad,Row,CSE\n");
    try {
        sis::parse_csv(in);
        FAIL() << "expected ValidationError";
    } catch (const sis::ValidationError& e) {
        EXPECT_NE(std::string(e.what()).find("line 2"), std::string::npos);
    }
    std::istringstream bad_email("1,Ali,Yilmaz,CSE,not-an-email\n");
    EXPECT_THROW(sis::parse_csv(bad_email), sis::ValidationError);
}
