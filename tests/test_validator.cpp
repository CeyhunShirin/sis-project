#include <gtest/gtest.h>

#include "validator.hpp"

using sis::ValidationError;

TEST(ParseId, AcceptsPositiveNumbers) {
    EXPECT_EQ(sis::parse_id("1001"), 1001);
    EXPECT_EQ(sis::parse_id("  7 "), 7);
    EXPECT_EQ(sis::parse_id("999999999"), 999999999);
}

TEST(ParseId, RejectsBadValues) {
    EXPECT_THROW(sis::parse_id(""), ValidationError);
    EXPECT_THROW(sis::parse_id("   "), ValidationError);
    EXPECT_THROW(sis::parse_id("0"), ValidationError);
    EXPECT_THROW(sis::parse_id("-5"), ValidationError);
    EXPECT_THROW(sis::parse_id("12a"), ValidationError);
    EXPECT_THROW(sis::parse_id("1.5"), ValidationError);
    EXPECT_THROW(sis::parse_id("1000000000"), ValidationError);  // 10 digits
}

TEST(ValidateName, AcceptsNormalNames) {
    EXPECT_EQ(sis::validate_name("Ali", "name"), "Ali");
    EXPECT_EQ(sis::validate_name("  Mary Ann ", "name"), "Mary Ann");
    EXPECT_EQ(sis::validate_name("O'Brien", "surname"), "O'Brien");
    EXPECT_EQ(sis::validate_name("Yılmaz-Çelik", "surname"), "Yılmaz-Çelik");  // UTF-8
}

TEST(ValidateName, RejectsBadNames) {
    EXPECT_THROW(sis::validate_name("", "name"), ValidationError);
    EXPECT_THROW(sis::validate_name("   ", "name"), ValidationError);
    EXPECT_THROW(sis::validate_name("Ali123", "name"), ValidationError);
    EXPECT_THROW(sis::validate_name("Ali; DROP TABLE", "name"), ValidationError);
    EXPECT_THROW(sis::validate_name(std::string(51, 'a'), "name"), ValidationError);
}

TEST(ValidateName, ErrorMessageNamesTheField) {
    try {
        sis::validate_name("", "surname");
        FAIL() << "expected ValidationError";
    } catch (const ValidationError& e) {
        EXPECT_NE(std::string(e.what()).find("surname"), std::string::npos);
    }
}

TEST(ValidateDepartment, Works) {
    EXPECT_EQ(sis::validate_department("CSE"), "CSE");
    EXPECT_EQ(sis::validate_department(" Software Eng. "), "Software Eng.");
    EXPECT_THROW(sis::validate_department("C"), ValidationError);
    EXPECT_THROW(sis::validate_department(std::string(21, 'x')), ValidationError);
    EXPECT_THROW(sis::validate_department("CSE;"), ValidationError);
}

TEST(ValidateEmail, AcceptsAndLowercases) {
    EXPECT_EQ(sis::validate_email("Ali@School.EDU"), "ali@school.edu");
    EXPECT_EQ(sis::validate_email("ali.yilmaz+x@stu.fbu.edu.tr"), "ali.yilmaz+x@stu.fbu.edu.tr");
}

TEST(ValidateEmail, RejectsBadAddresses) {
    EXPECT_THROW(sis::validate_email(""), ValidationError);
    EXPECT_THROW(sis::validate_email("ali"), ValidationError);
    EXPECT_THROW(sis::validate_email("ali@"), ValidationError);
    EXPECT_THROW(sis::validate_email("@school.edu"), ValidationError);
    EXPECT_THROW(sis::validate_email("ali@school"), ValidationError);
    EXPECT_THROW(sis::validate_email("a li@school.edu"), ValidationError);
    EXPECT_THROW(sis::validate_email(std::string(95, 'a') + "@b.com"), ValidationError);
}

TEST(Helpers, TrimAndUtf8Length) {
    EXPECT_EQ(sis::trim("  hi \n"), "hi");
    EXPECT_EQ(sis::trim("   "), "");
    EXPECT_EQ(sis::utf8_length("Çağla"), 5u);
    EXPECT_EQ(sis::utf8_length("abc"), 3u);
}

TEST(ValidateName, LengthBoundary) {
    EXPECT_EQ(sis::validate_name(std::string(50, 'a'), "name"), std::string(50, 'a'));
    EXPECT_THROW(sis::validate_name(std::string(51, 'a'), "name"), ValidationError);
}

TEST(ValidateEmail, RejectsMoreBadShapes) {
    EXPECT_THROW(sis::validate_email("ali@@school.edu"), ValidationError);
    EXPECT_THROW(sis::validate_email("ali@school..edu"), ValidationError);
    EXPECT_THROW(sis::validate_email("ali@school.edu;DROP"), ValidationError);
}

TEST(ValidateEmail, TrimsOuterSpaces) {
    EXPECT_EQ(sis::validate_email("  ali@school.edu  "), "ali@school.edu");
}
