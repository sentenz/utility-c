// SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <mxml.h>

#include "utility-c/utils/xml.h"

namespace {

struct XmlTreeDeleter
{
  void operator()(mxml_node_t *tree) const
  {
    xml_free(tree);
  }
};

const char kXmlSample[] =
    "<?xml version=\"1.0\"?>\n"
    "<UANodeSet>\n"
    "  <UAVariable NodeId=\"ns=2;i=1234\">\n"
    "    <Value>old</Value>\n"
    "  </UAVariable>\n"
    "  <UAVariable NodeId=\"ns=2;i=5678\">\n"
    "    <Value>other</Value>\n"
    "  </UAVariable>\n"
    "  <UAVariable NodeId=\"ns=3;i=3\"><Value>other namespace</Value></UAVariable>\n"
    "</UANodeSet>\n";

std::unique_ptr<mxml_node_t, XmlTreeDeleter> make_tree()
{
  return std::unique_ptr<mxml_node_t, XmlTreeDeleter>(xml_fromString(kXmlSample));
}

}  // namespace

TEST(XmlTest, FromString)
{
  // In-Got-Want
  struct Tests
  {
    std::string label;

    struct In
    {
      const char *xml;
    } in;

    struct Want
    {
      bool should_parse;
    } want;
  };

  // Table-Driven Testing
  const std::vector<Tests> tests = {
    {"valid-xml", {kXmlSample}, {true}},
  };

  for (const auto &tc : tests)
  {
    SCOPED_TRACE(tc.label);

    // Arrange
    // No setup needed

    // Act
    std::unique_ptr<mxml_node_t, XmlTreeDeleter> got(xml_fromString(tc.in.xml));

    // Assert
    if (tc.want.should_parse)
    {
      EXPECT_NE(got.get(), nullptr);
    }
    else
    {
      EXPECT_EQ(got.get(), nullptr);
    }
  }
}

TEST(XmlTest, ParseAttribute)
{
  // In-Got-Want
  struct Tests
  {
    std::string label;

    struct In
    {
      const char *attribute;
    } in;

    struct Want
    {
      const char *expected;
    } want;
  };

  auto tree = make_tree();
  ASSERT_NE(tree.get(), nullptr);

  mxml_node_t *node = mxmlFindElement(tree.get(), tree.get(), "UAVariable", nullptr, nullptr, MXML_DESCEND);
  ASSERT_NE(node, nullptr);

  // Table-Driven Testing
  const std::vector<Tests> tests = {
    {"nodeid", {"NodeId"}, {"ns=2;i=1234"}},
    {"missing", {"Missing"}, {nullptr}},
    {"null-attribute", {nullptr}, {nullptr}},
  };

  for (const auto &tc : tests)
  {
    SCOPED_TRACE(tc.label);

    // Arrange
    // No setup needed

    // Act
    char *got = xml_parseAttribute(node, tc.in.attribute);

    // Assert
    EXPECT_STREQ(got, tc.want.expected);
  }
}

TEST(XmlTest, FindIdentifier)
{
  // In-Got-Want
  struct Tests
  {
    std::string label;

    struct In
    {
      const char *node_id;
      const char *sequence;
    } in;

    struct Want
    {
      uint32_t identifier;
    } want;
  };

  // Table-Driven Testing
  const std::vector<Tests> tests = {
    {"nodeid", {"ns=2;i=1234", "NodeId"}, {1234}},
    {"missing", {"ns=2;i=1234", "Missing"}, {0}},
    {"null-sequence", {"ns=2;i=1234", nullptr}, {0}},
    {"minimum-positive", {"ns=2;i=1", "NodeId"}, {1}},
    {"maximum-uint32", {"ns=2;i=4294967295", "NodeId"}, {UINT32_MAX}},
    {"overflow", {"ns=2;i=4294967296", "NodeId"}, {0}},
    {"trailing-text", {"ns=2;i=1234extra", "NodeId"}, {0}},
    {"negative", {"ns=2;i=-1", "NodeId"}, {0}},
    {"empty-identifier", {"ns=2;i=", "NodeId"}, {0}},
    {"string-identifier", {"ns=2;s=1234", "NodeId"}, {0}},
    {"default-namespace", {"i=42", "NodeId"}, {42}},
    {"zero", {"ns=2;i=0", "NodeId"}, {0}},
    {"null-node", {nullptr, "NodeId"}, {0}},
  };

  for (const auto &tc : tests)
  {
    SCOPED_TRACE(tc.label);

    // Arrange
    std::unique_ptr<mxml_node_t, XmlTreeDeleter> node;
    if (tc.in.node_id != nullptr)
    {
      const std::string source = std::string("<UAVariable NodeId=\"") + tc.in.node_id + "\"/>";
      node.reset(xml_fromString(source.c_str()));
      EXPECT_NE(node.get(), nullptr);
      if (node == nullptr)
      {
        continue;
      }
    }

    // Act
    const auto got = xml_findIdentifier(node.get(), tc.in.sequence);

    // Assert
    EXPECT_EQ(got, tc.want.identifier);
  }
}


TEST(XmlTest, ExistIdentifier)
{
  // In-Got-Want
  struct Tests
  {
    std::string label;

    struct In
    {
      mxml_node_t *tree;
      uint32_t identifier;
    } in;

    struct Want
    {
      bool expected;
    } want;
  };

  auto tree = make_tree();
  ASSERT_NE(tree.get(), nullptr);

  // Table-Driven Testing
  const std::vector<Tests> tests = {
    {"exists", {tree.get(), 1234}, {true}},
    {"missing", {tree.get(), 9999}, {false}},
    {"null-tree", {nullptr, 1234}, {false}},
    {"zero-identifier", {tree.get(), 0}, {false}},
    {"other-namespace", {tree.get(), 3}, {false}},
  };

  for (const auto &tc : tests)
  {
    SCOPED_TRACE(tc.label);

    // Arrange
    // No setup needed

    // Act
    bool got = xml_existIdentifier(tc.in.tree, "UAVariable", "NodeId", tc.in.identifier);

    // Assert
    EXPECT_EQ(got, tc.want.expected);
  }
}

TEST(XmlTest, GetIdentifier)
{
  // In-Got-Want
  struct Tests
  {
    std::string label;

    struct In
    {
      uint32_t identifier;
    } in;

    struct Want
    {
      bool should_exist;
    } want;
  };

  auto tree = make_tree();
  ASSERT_NE(tree.get(), nullptr);

  // Table-Driven Testing
  const std::vector<Tests> tests = {
    {"exists", {1234}, {true}},
    {"missing", {9999}, {false}},
  };

  for (const auto &tc : tests)
  {
    SCOPED_TRACE(tc.label);

    // Arrange
    // No setup needed

    // Act
    mxml_node_t *got = xml_getIdentifier(tree.get(), "UAVariable", "NodeId", tc.in.identifier);

    // Assert
    if (tc.want.should_exist)
    {
      EXPECT_NE(got, nullptr);
    }
    else
    {
      EXPECT_EQ(got, nullptr);
    }
  }
}

TEST(XmlTest, LookupAfterStringIdentifier)
{
  const char source[] =
      "<UANodeSet>"
      "<UAVariable NodeId=\"ns=2;s=label\"/>"
      "<UAVariable NodeId=\"ns=3;i=42\"><Value>other</Value></UAVariable>"
      "<UAVariable NodeId=\"ns=2;i=42\"><Value>expected</Value></UAVariable>"
      "</UANodeSet>";
  std::unique_ptr<mxml_node_t, XmlTreeDeleter> tree(xml_fromString(source));
  ASSERT_NE(tree.get(), nullptr);

  EXPECT_STREQ(xml_getAttribute(tree.get(), "UAVariable", "NodeId", "Value", 42), "expected");
}

TEST(XmlTest, GetSetAttribute)
{
  // In-Got-Want
  struct Tests
  {
    std::string label;

    struct In
    {
      uint32_t identifier;
      const char *value;
    } in;

    struct Want
    {
      bool updated;
      const char *before;
      const char *value;
    } want;
  };

  const char source[] =
      "<UANodeSet>"
      "<UAVariable NodeId=\"ns=2;i=1234\"><Value>old</Value></UAVariable>"
      "<UAVariable NodeId=\"ns=2;i=1\"/>"
      "<UAVariable NodeId=\"ns=2;i=2\"><Value><Int32>42</Int32></Value></UAVariable>"
      "<UAVariable NodeId=\"ns=3;i=3\"><Value>other namespace</Value></UAVariable>"
      "</UANodeSet>";

  // Table-Driven Testing
  const std::vector<Tests> tests = {
    {"set-existing", {1234, "new"}, {true, "old", "new"}},
    {"missing-value", {1, "wrong"}, {false, nullptr, nullptr}},
    {"nested-value", {2, "43"}, {true, "42", "43"}},
    {"other-namespace", {3, "wrong"}, {false, nullptr, nullptr}},
    {"missing-identifier", {9999, "wrong"}, {false, nullptr, nullptr}},
    {"null-value", {1234, nullptr}, {false, "old", "old"}},
  };

  for (const auto &tc : tests)
  {
    SCOPED_TRACE(tc.label);

    // Arrange
    std::unique_ptr<mxml_node_t, XmlTreeDeleter> tree(xml_fromString(source));
    EXPECT_NE(tree.get(), nullptr);
    if (tree == nullptr)
    {
      continue;
    }

    EXPECT_STREQ(xml_getAttribute(tree.get(), "UAVariable", "NodeId", "Value", tc.in.identifier),
                 tc.want.before);

    // Act
    const bool got_updated = xml_setAttribute(tree.get(), "UAVariable", "NodeId", "Value",
                                             tc.in.identifier, tc.in.value);
    const char *got = xml_getAttribute(tree.get(), "UAVariable", "NodeId", "Value", tc.in.identifier);

    // Assert
    EXPECT_EQ(got_updated, tc.want.updated);
    EXPECT_STREQ(got, tc.want.value);
    if (!tc.want.updated)
    {
      EXPECT_STREQ(xml_getAttribute(tree.get(), "UAVariable", "NodeId", "Value", 2), "42");
    }
  }
}
