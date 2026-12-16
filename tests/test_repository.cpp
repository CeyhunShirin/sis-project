// Integration tests: they talk to a REAL PostgreSQL server.
//
// Set TEST_DB_HOST, TEST_DB_PORT, TEST_DB_NAME, TEST_DB_USER and
// TEST_DB_PASSWORD to run them (CI does this with a postgres service).
// Without TEST_DB_HOST the tests are skipped, so unit tests still pass on a
// machine with no database.
//
// WARNING: the tests DROP and recreate the "students" table of that database.

#include <gtest/gtest.h>

#include <cstdlib>
#include <memory>
#include <sstream>

#include "cli.hpp"
#include "config.hpp"
#include "repository.hpp"

namespace {

sis::Student make(int id, const std::string& name, const std::string& email,
                  const std::string& dept = "CSE") {
    return sis::Student{id, name, "Tester", dept, email};
}

class RepositoryTest : public ::testing::Test {
protected:
    void SetUp() override {
        if (std::getenv("TEST_DB_HOST") == nullptr) {
            GTEST_SKIP() << "TEST_DB_HOST is not set: skipping database tests";
        }
        const sis::DbConfig cfg = sis::DbConfig::from_env("TEST_DB_");
        conn_ = std::make_unique<pqxx::connection>(
            sis::connect_with_retry(cfg.connection_string(), 10, 1));
        {
            pqxx::work tx(*conn_);
            tx.exec("DROP TABLE IF EXISTS students");
            tx.commit();
        }
        repo_ = std::make_unique<sis::StudentRepository>(*conn_);
        repo_->ensure_schema();
    }

    std::unique_ptr<pqxx::connection> conn_;
    std::unique_ptr<sis::StudentRepository> repo_;
};

TEST_F(RepositoryTest, AddAndGet) {
    repo_->add(make(1, "Ali", "ali@school.edu"));
    const auto got = repo_->get(1);
    ASSERT_TRUE(got.has_value());
    EXPECT_EQ(got->name, "Ali");
    EXPECT_EQ(got->email, "ali@school.edu");
    EXPECT_FALSE(repo_->get(2).has_value());
}

TEST_F(RepositoryTest, SchemaCanBeCreatedTwice) {
    EXPECT_NO_THROW(repo_->ensure_schema());
    EXPECT_NO_THROW(repo_->ensure_schema());
}

TEST_F(RepositoryTest, DuplicateIdAndEmailAreRejected) {
    repo_->add(make(1, "Ali", "ali@school.edu"));
    EXPECT_THROW(repo_->add(make(1, "Other", "other@school.edu")), sis::DuplicateError);
    EXPECT_THROW(repo_->add(make(2, "Other", "ali@school.edu")), sis::DuplicateError);
    EXPECT_EQ(repo_->count(), 1u);  // the failed inserts left nothing behind
}

TEST_F(RepositoryTest, ListIsSortedAndFilterable) {
    repo_->add(make(30, "C", "c@school.edu", "EEE"));
    repo_->add(make(10, "A", "a@school.edu", "CSE"));
    repo_->add(make(20, "B", "b@school.edu", "CSE"));

    const auto all = repo_->list();
    ASSERT_EQ(all.size(), 3u);
    EXPECT_EQ(all[0].id, 10);
    EXPECT_EQ(all[2].id, 30);

    const auto cse = repo_->list("cse");  // filter ignores case
    ASSERT_EQ(cse.size(), 2u);
    EXPECT_EQ(cse[1].id, 20);
}

TEST_F(RepositoryTest, UpdateChangesOnlyGivenFields) {
    repo_->add(make(1, "Ali", "ali@school.edu"));
    sis::StudentUpdate changes;
    changes.email = "ali.new@school.edu";
    EXPECT_TRUE(repo_->update(1, changes));

    const auto got = repo_->get(1);
    ASSERT_TRUE(got.has_value());
    EXPECT_EQ(got->email, "ali.new@school.edu");
    EXPECT_EQ(got->name, "Ali");  // untouched
}

TEST_F(RepositoryTest, UpdateMissingStudentReturnsFalse) {
    sis::StudentUpdate changes;
    changes.name = "Nobody";
    EXPECT_FALSE(repo_->update(99, changes));
}

TEST_F(RepositoryTest, UpdateToUsedEmailIsRejected) {
    repo_->add(make(1, "Ali", "ali@school.edu"));
    repo_->add(make(2, "Ayse", "ayse@school.edu"));
    sis::StudentUpdate changes;
    changes.email = "ali@school.edu";
    EXPECT_THROW(repo_->update(2, changes), sis::DuplicateError);
    EXPECT_EQ(repo_->get(2)->email, "ayse@school.edu");
}

TEST_F(RepositoryTest, RemoveWorks) {
    repo_->add(make(1, "Ali", "ali@school.edu"));
    EXPECT_TRUE(repo_->remove(1));
    EXPECT_FALSE(repo_->remove(1));
    EXPECT_EQ(repo_->count(), 0u);
}

TEST_F(RepositoryTest, ImportCommitsEverythingOnSuccess) {
    const std::size_t n = repo_->import_all({make(1, "A", "a@school.edu"),
                                             make(2, "B", "b@school.edu"),
                                             make(3, "C", "c@school.edu")});
    EXPECT_EQ(n, 3u);
    EXPECT_EQ(repo_->count(), 3u);
}

// The key transaction test: one bad row must undo the rows before it.
TEST_F(RepositoryTest, ImportRollsBackEverythingOnFailure) {
    repo_->add(make(2, "Existing", "existing@school.edu"));
    EXPECT_THROW(repo_->import_all({make(1, "A", "a@school.edu"),
                                    make(2, "Clash", "clash@school.edu"),  // duplicate id
                                    make(3, "C", "c@school.edu")}),
                 sis::DuplicateError);
    EXPECT_EQ(repo_->count(), 1u);  // only the row that existed before
    EXPECT_FALSE(repo_->get(1).has_value());
    EXPECT_FALSE(repo_->get(3).has_value());
}

// ---- Whole CLI, end to end, through run_command ----

class CliFlowTest : public RepositoryTest {
protected:
    int run(const std::vector<std::string>& args, const std::string& input = "") {
        std::istringstream in(input);
        out_.str("");
        err_.str("");
        return sis::run_command(sis::parse_args(args), *repo_, in, out_, err_);
    }
    std::ostringstream out_;
    std::ostringstream err_;
};

TEST_F(CliFlowTest, FullCrudCycle) {
    EXPECT_EQ(run({"add", "--id", "1001", "--name", "Ali", "--surname", "Yilmaz", "--dept", "CSE",
                   "--email", "Ali@School.edu"}),
              sis::kExitOk);
    EXPECT_NE(out_.str().find("added"), std::string::npos);

    EXPECT_EQ(run({"list"}), sis::kExitOk);
    EXPECT_NE(out_.str().find("ali@school.edu"), std::string::npos);  // stored lower-case
    EXPECT_NE(out_.str().find("1 student(s)"), std::string::npos);

    EXPECT_EQ(run({"update", "--id", "1001", "--dept", "EEE"}), sis::kExitOk);
    EXPECT_EQ(run({"get", "--id", "1001"}), sis::kExitOk);
    EXPECT_NE(out_.str().find("EEE"), std::string::npos);

    EXPECT_EQ(run({"delete", "--id", "1001"}), sis::kExitOk);
    EXPECT_EQ(run({"count"}), sis::kExitOk);
    EXPECT_EQ(out_.str(), "0\n");
}

TEST_F(CliFlowTest, UserErrorsReturnCodeOneAndStoreNothing) {
    // invalid email
    EXPECT_EQ(run({"add", "--id", "1", "--name", "Ali", "--surname", "Y", "--dept", "CSE",
                   "--email", "bad"}),
              sis::kExitUserError);
    EXPECT_NE(err_.str().find("Invalid input"), std::string::npos);
    // missing option
    EXPECT_EQ(run({"add", "--id", "1"}), sis::kExitUserError);
    // not found
    EXPECT_EQ(run({"get", "--id", "42"}), sis::kExitUserError);
    EXPECT_EQ(run({"delete", "--id", "42"}), sis::kExitUserError);
    EXPECT_EQ(run({"update", "--id", "42", "--name", "X"}), sis::kExitUserError);
    // update with nothing to change
    EXPECT_EQ(run({"update", "--id", "42"}), sis::kExitUserError);
    EXPECT_EQ(repo_->count(), 0u);
}

TEST_F(CliFlowTest, DuplicateGivesFriendlyMessage) {
    const std::vector<std::string> add = {"add", "--id", "5", "--name", "Ali", "--surname", "Y",
                                          "--dept", "CSE", "--email", "a@school.edu"};
    EXPECT_EQ(run(add), sis::kExitOk);
    EXPECT_EQ(run(add), sis::kExitUserError);
    EXPECT_NE(err_.str().find("already exists"), std::string::npos);
}

TEST_F(CliFlowTest, ImportFromCsvIsAllOrNothing) {
    EXPECT_EQ(run({"import"},
                  "id,name,surname,department,email\n"
                  "1,Ali,Yilmaz,CSE,ali@school.edu\n"
                  "2,Ayse,Kaya,EEE,ayse@school.edu\n"),
              sis::kExitOk);
    EXPECT_EQ(repo_->count(), 2u);

    // second file contains a clash on id 2: nothing of it may be stored
    EXPECT_EQ(run({"import"},
                  "3,Can,Demir,CSE,can@school.edu\n"
                  "2,Clash,Row,CSE,clash@school.edu\n"),
              sis::kExitUserError);
    EXPECT_EQ(repo_->count(), 2u);

    // a malformed line is rejected before the database is touched
    EXPECT_EQ(run({"import"}, "9,Bad,Row,CSE\n"), sis::kExitUserError);
    EXPECT_EQ(repo_->count(), 2u);
}

TEST_F(CliFlowTest, ListCsvAndDepartmentFilter) {
    run({"add", "--id", "1", "--name", "A", "--surname", "B", "--dept", "CSE", "--email",
         "a@school.edu"});
    run({"add", "--id", "2", "--name", "C", "--surname", "D", "--dept", "EEE", "--email",
         "c@school.edu"});
    EXPECT_EQ(run({"list", "--dept", "eee", "--format", "csv"}), sis::kExitOk);
    EXPECT_NE(out_.str().find("2,C,D,EEE,c@school.edu"), std::string::npos);
    EXPECT_EQ(out_.str().find("a@school.edu"), std::string::npos);
    EXPECT_EQ(run({"list", "--format", "xml"}), sis::kExitUserError);
}

}  // namespace
