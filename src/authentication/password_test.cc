// SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include "utility-c/authentication/password.h"

TEST(PasswordTest, Hash)
{
  // In-Got-Want
  struct Tests
  {
    std::string label;

    struct In
    {
      const char *password;
    } in;

    struct Want
    {
      bool should_hash;
    } want;
  };

  // Table-Driven Testing
  const std::vector<Tests> tests = {
    {"valid-password", {"secret"}, {true}},
    {"null-password", {nullptr}, {false}},
  };

  for (const auto &tc : tests)
  {
    SCOPED_TRACE(tc.label);

    // Arrange
    // No setup needed

    // Act
    std::unique_ptr<char, decltype(&free)> got(password_hash(tc.in.password), free);

    // Assert
    if (tc.want.should_hash)
    {
      EXPECT_NE(got.get(), nullptr);
      if (got != nullptr)
      {
        EXPECT_NE(got.get()[0], '\0');
      }
    }
    else
    {
      EXPECT_EQ(got.get(), nullptr);
    }
  }
}

TEST(PasswordTest, Verify)
{
  // In-Got-Want
  struct Tests
  {
    std::string label;

    struct In
    {
      const char *password;
      const char *verify_password;
    } in;

    struct Want
    {
      bool expect_ok;
    } want;
  };

  // Table-Driven Testing
  const std::vector<Tests> tests = {
    {"correct-password", {"secret", "secret"}, {true}},
    {"wrong-password", {"secret", "wrong"}, {false}},
    {"null-password", {"secret", nullptr}, {false}},
    {"empty-password-mismatch", {"secret", ""}, {false}},
  };

  for (const auto &tc : tests)
  {
    SCOPED_TRACE(tc.label);

    // Arrange
    std::unique_ptr<char, decltype(&free)> hash(password_hash(tc.in.password), free);
    EXPECT_NE(hash.get(), nullptr);
    if (hash == nullptr)
    {
      continue;
    }

    // Act
    int got = password_verify(tc.in.verify_password, hash.get());

    // Assert
    if (tc.want.expect_ok)
    {
      EXPECT_EQ(got, 0);
    }
    else
    {
      EXPECT_NE(got, 0);
    }
  }
}
