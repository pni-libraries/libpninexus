//
// (c) Copyright 2026 DESY
//
// This file is part of libpninexus.
//
// libpninexus is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 2 of the License, or
// (at your option) any later version.
//
// libpninexus is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with libpninexus.  If not, see <http://www.gnu.org/licenses/>.
// ===========================================================================
//
// Authors:
//         Jan Kotanski <jan.kotanski@desy.de>
// Created on: Nov 30, 2026

#include <boost/test/unit_test.hpp>
#include <h5cpp/hdf5.hpp>
#include <pni/nexus/xml/create.hpp>
#include <pni/nexus/xml/dialect.hpp>
#include <cstdint>
#include <string>
#include <vector>

namespace {

const std::string source =
    "<datasource type=\"CLIENT\" name=\"src\"><record name=\"src\"/>"
    "</datasource>";

const std::string dialect_xml =
    "<group name=\"entry\" type=\"NXentry\">"
    "<group name=\"data\" type=\"NXdata\" signal=\"counts\""
    " ignoreExtraFields=\"true\">"
    // a scalar STEP field
    "<field name=\"counts\" type=\"NX_INT32\" units=\"counts\""
    " signal=\"1\" axis=\"2\" primary=\"1\">"
    "<strategy mode=\"STEP\"/>" + source + "</field>"
    // a STEP image
    "<field name=\"image\" type=\"NX_UINT16\">"
    "<dimensions rank=\"2\"><dim index=\"1\" value=\"4\"/>"
    "<dim index=\"2\" value=\"5\"/></dimensions>"
    "<strategy mode=\"STEP\"/>" + source + "</field>"
    // growing along the second dimension
    "<field name=\"grown\" type=\"NX_FLOAT64\">"
    "<dimensions rank=\"1\"><dim index=\"1\" value=\"3\"/></dimensions>"
    "<strategy mode=\"STEP\" grows=\"2\"/>" + source + "</field>"
    // a chunk without the growing dimension
    "<field name=\"chunked\" type=\"NX_FLOAT64\">"
    "<dimensions rank=\"1\"><dim index=\"1\" value=\"10\"/></dimensions>"
    "<chunk rank=\"1\"><dim index=\"1\" value=\"5\"/></chunk>"
    "<strategy mode=\"STEP\"/>" + source + "</field>"
    // a chunk without the growing dimension, growing along the second one
    "<field name=\"grown_chunked\" type=\"NX_FLOAT64\">"
    "<dimensions rank=\"1\"><dim index=\"1\" value=\"100\"/></dimensions>"
    "<chunk rank=\"1\"><dim index=\"1\" value=\"50\"/></chunk>"
    "<strategy mode=\"STEP\" grows=\"2\"/>" + source + "</field>"
    // a STEP string
    "<field name=\"title\" type=\"NX_CHAR\">"
    "<strategy mode=\"STEP\"/>$datasources.title</field>"
    // not growing: INIT and STEP without a datasource
    "<field name=\"init\" type=\"NX_INT32\">"
    "<dimensions rank=\"1\"><dim index=\"1\" value=\"3\"/></dimensions>"
    "<strategy mode=\"INIT\"/>" + source + "</field>"
    "<field name=\"nosource\" type=\"NX_INT32\">"
    "<dimensions rank=\"1\"><dim index=\"1\" value=\"3\"/></dimensions>"
    "<strategy mode=\"STEP\"/></field>"
    // typed attributes and a fallback to strings
    "<field name=\"transformation\" type=\"NX_FLOAT64\""
    " vector=\"0 0 1\" offset=\"0 0 1\" transformation_type=\"rotation\">"
    "1.5</field>"
    "</group>"
    "</group>";

hdf5::node::Dataset dataset(const hdf5::node::Group &root,
                            const std::string &name)
{
  return hdf5::node::get_node(root, "/entry/data/" + name);
}

hdf5::dataspace::Simple space(const hdf5::node::Dataset &field)
{
  return hdf5::dataspace::Simple(field.dataspace());
}

hdf5::Dimensions unlimited(size_t rank)
{
  return hdf5::Dimensions(rank, H5S_UNLIMITED);
}

hdf5::datatype::Class attribute_class(const hdf5::node::Node &node,
                                      const std::string &name)
{
  return node.attributes[name].datatype().get_class();
}

} // anonymous namespace

struct DialectFixture
{
    hdf5::file::File file;
    hdf5::node::Group root_group;

    DialectFixture()
    {
      file = hdf5::file::create("dialect_test.nxs",
                                hdf5::file::AccessFlags::Truncate);
      root_group = file.root();
    }
};

BOOST_AUTO_TEST_SUITE(NexusXMLTest)
BOOST_AUTO_TEST_SUITE(DialectTest)

BOOST_AUTO_TEST_CASE(test_dialect_scope)
{
  using namespace pni::nexus::xml;
  BOOST_CHECK(DialectScope::current() == Dialect::PNINEXUS);
  {
    DialectScope outer(Dialect::NEXDATAS);
    BOOST_CHECK(DialectScope::current() == Dialect::NEXDATAS);
    {
      DialectScope inner(Dialect::PNINEXUS);
      BOOST_CHECK(DialectScope::current() == Dialect::PNINEXUS);
    }
    BOOST_CHECK(DialectScope::current() == Dialect::NEXDATAS);
  }
  BOOST_CHECK(DialectScope::current() == Dialect::PNINEXUS);
}

BOOST_FIXTURE_TEST_SUITE(TestNexdatasDialect, DialectFixture)

BOOST_AUTO_TEST_CASE(test_step_fields)
{
  using namespace pni::nexus::xml;
  create_from_string_with_report(root_group, dialect_xml, Dialect::NEXDATAS);
  BOOST_CHECK(DialectScope::current() == Dialect::PNINEXUS);

  auto field = dataset(root_group, "counts");
  BOOST_CHECK(space(field).current_dimensions() == hdf5::Dimensions({0}));
  BOOST_CHECK(space(field).maximum_dimensions() == unlimited(1));
  BOOST_CHECK(field.creation_list().chunk() == hdf5::Dimensions({1}));

  field = dataset(root_group, "image");
  BOOST_CHECK(space(field).current_dimensions() ==
              hdf5::Dimensions({0, 4, 5}));
  BOOST_CHECK(space(field).maximum_dimensions() == unlimited(3));
  BOOST_CHECK(field.creation_list().chunk() == hdf5::Dimensions({1, 4, 5}));

  field = dataset(root_group, "grown");
  BOOST_CHECK(space(field).current_dimensions() == hdf5::Dimensions({3, 0}));
  BOOST_CHECK(space(field).maximum_dimensions() == unlimited(2));
  BOOST_CHECK(field.creation_list().chunk() == hdf5::Dimensions({3, 1}));

  field = dataset(root_group, "chunked");
  BOOST_CHECK(space(field).current_dimensions() == hdf5::Dimensions({0, 10}));
  BOOST_CHECK(field.creation_list().chunk() == hdf5::Dimensions({1, 5}));

  // the omitted growing dimension gets 1 at the grows position
  field = dataset(root_group, "grown_chunked");
  BOOST_CHECK(space(field).current_dimensions() ==
              hdf5::Dimensions({100, 0}));
  BOOST_CHECK(field.creation_list().chunk() == hdf5::Dimensions({50, 1}));

  field = dataset(root_group, "title");
  BOOST_CHECK(field.dataspace().type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(space(field).current_dimensions() == hdf5::Dimensions({0}));
  BOOST_CHECK(space(field).maximum_dimensions() == unlimited(1));
  // the datasource is not written as data
  BOOST_CHECK_EQUAL(field.dataspace().size(), 0);

  // fields which do not grow keep the default shapes
  field = dataset(root_group, "init");
  BOOST_CHECK(space(field).current_dimensions() == hdf5::Dimensions({3}));
  BOOST_CHECK(space(field).maximum_dimensions() ==
              hdf5::Dimensions({H5S_UNLIMITED}));
  field = dataset(root_group, "nosource");
  BOOST_CHECK(space(field).current_dimensions() == hdf5::Dimensions({3}));
}

BOOST_AUTO_TEST_CASE(test_typed_attributes)
{
  using namespace pni::nexus::xml;
  create_from_string_with_report(root_group, dialect_xml, Dialect::NEXDATAS);

  auto field = dataset(root_group, "counts");
  int64_t signal = 0, axis = 0;
  int32_t primary = 0;
  BOOST_CHECK(attribute_class(field, "signal") ==
              hdf5::datatype::Class::Integer);
  BOOST_CHECK_EQUAL(field.attributes["signal"].datatype().size(), 8u);
  field.attributes["signal"].read(signal);
  field.attributes["axis"].read(axis);
  BOOST_CHECK_EQUAL(signal, 1);
  BOOST_CHECK_EQUAL(axis, 2);
  BOOST_CHECK_EQUAL(field.attributes["primary"].datatype().size(), 4u);
  field.attributes["primary"].read(primary);
  BOOST_CHECK_EQUAL(primary, 1);
  BOOST_CHECK(attribute_class(field, "units") ==
              hdf5::datatype::Class::String);

  field = dataset(root_group, "transformation");
  BOOST_CHECK(attribute_class(field, "vector") ==
              hdf5::datatype::Class::Float);
  std::vector<double> vector(3);
  field.attributes["vector"].read(vector);
  BOOST_CHECK(vector == std::vector<double>({0, 0, 1}));
  // not an integer, written as a string
  BOOST_CHECK(attribute_class(field, "offset") ==
              hdf5::datatype::Class::String);

  hdf5::node::Group data = hdf5::node::get_node(root_group, "/entry/data");
  // a name, written as a string
  BOOST_CHECK(attribute_class(data, "signal") ==
              hdf5::datatype::Class::String);
  BOOST_CHECK(attribute_class(data, "ignoreExtraFields") ==
              hdf5::datatype::Class::Enum);
  BOOST_CHECK(attribute_class(data, "NX_class") ==
              hdf5::datatype::Class::String);
}

BOOST_AUTO_TEST_CASE(test_datasource_links)
{
  using namespace pni::nexus::xml;
  const std::string xml =
      "<group name=\"entry\" type=\"NXentry\">"
      "<field name=\"counts\" type=\"NX_INT32\"/>"
      "<link name=\"fallback\" target=\"/entry/counts\">"
      "<datasource type=\"CLIENT\" name=\"target\"/></link>"
      "</group>";
  hdf5::node::Group nexdatas(root_group, "nexdatas");
  SkippedObjects skipped = create_from_string_with_report(
      nexdatas, xml, Dialect::NEXDATAS);
  // the target is provided by the datasource, the attribute is a fallback
  BOOST_REQUIRE_EQUAL(skipped.size(), 1u);
  BOOST_CHECK_EQUAL(skipped[0].path, "/nexdatas/entry/fallback");
  BOOST_CHECK(skipped[0].xml.find("target=\"/entry/counts\"") !=
              std::string::npos);
  hdf5::node::Group entry = nexdatas.nodes["entry"];
  BOOST_CHECK(!entry.links.exists("fallback"));

  hdf5::node::Group pninexus(root_group, "pninexus");
  skipped = create_from_string_with_report(pninexus, xml);
  BOOST_CHECK(skipped.empty());
  entry = pninexus.nodes["entry"];
  BOOST_CHECK(entry.links.exists("fallback"));
}

BOOST_AUTO_TEST_CASE(test_pninexus_dialect)
{
  using namespace pni::nexus::xml;
  // the default dialect is not changed
  create_from_string(root_group, dialect_xml);

  auto field = dataset(root_group, "image");
  BOOST_CHECK(space(field).current_dimensions() == hdf5::Dimensions({4, 5}));
  BOOST_CHECK(space(field).maximum_dimensions() ==
              hdf5::Dimensions({H5S_UNLIMITED, 5}));

  field = dataset(root_group, "title");
  BOOST_CHECK(field.dataspace().type() == hdf5::dataspace::Type::Scalar);

  field = dataset(root_group, "counts");
  BOOST_CHECK(attribute_class(field, "signal") ==
              hdf5::datatype::Class::String);
  field = dataset(root_group, "transformation");
  BOOST_CHECK(attribute_class(field, "vector") ==
              hdf5::datatype::Class::String);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
