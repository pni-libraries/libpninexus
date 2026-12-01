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
#include <pni/nexus/xml/skipped_objects.hpp>
#include <pni/nexus/xml/node.hpp>
#include <pni/nexus/xml/object_builder.hpp>
#include <string>

namespace {

const std::string skipped_xml =
    "<group name=\"entry\" type=\"NXentry\">"
    "<field name=\"title\" type=\"NX_CHAR\">scan</field>"
    // a link created from the XML
    "<link name=\"title_link\" target=\"/entry/title\"/>"
    // a link with a target provided by a datasource
    "<link name=\"pixel_mask\">"
    "<datasource type=\"PYEVAL\" name=\"mask_link\">"
    "<result>ds.result = 'mask.h5://data'</result>"
    "</datasource><strategy mode=\"INIT\"/>"
    "</link>"
    "<group name=\"data\" type=\"NXdata\">"
    // a virtual dataset with maps filled during the scan
    "<vds name=\"counter\" type=\"NX_FLOAT32\">"
    "<dimensions rank=\"2\"/>"
    "<map>$datasources.countermap<strategy mode=\"STEP\"/></map>"
    "</vds>"
    "</group>"
    "</group>";

} // anonymous namespace

struct SkippedObjectsFixture
{
    hdf5::file::File file;
    hdf5::node::Group root_group;

    SkippedObjectsFixture()
    {
      file = hdf5::file::create("skipped_objects_test.nxs",
                                hdf5::file::AccessFlags::Truncate);
      root_group = file.root();
    }
};

BOOST_AUTO_TEST_SUITE(NexusXMLTest)
BOOST_AUTO_TEST_SUITE(SkippedObjectsTest)

BOOST_FIXTURE_TEST_SUITE(TestSkippedObjects, SkippedObjectsFixture)

BOOST_AUTO_TEST_CASE(test_create_with_report)
{
  using namespace pni::nexus::xml;
  SkippedObjects skipped = create_from_string_with_report(root_group,
                                                          skipped_xml);

  // the other objects are created
  BOOST_CHECK(root_group.nodes.exists("entry"));
  hdf5::node::Group entry = root_group.nodes["entry"];
  BOOST_CHECK(entry.links.exists("title_link"));
  BOOST_CHECK(!entry.links.exists("pixel_mask"));

  BOOST_REQUIRE_EQUAL(skipped.size(), 2u);

  BOOST_CHECK_EQUAL(skipped[0].tag, "link");
  BOOST_CHECK_EQUAL(skipped[0].path, "/entry/pixel_mask");
  BOOST_CHECK_EQUAL(skipped[0].reason, "link target provided by a datasource");
  BOOST_CHECK(skipped[0].xml.find("<link name=\"pixel_mask\">") == 0);
  BOOST_CHECK(skipped[0].xml.find("<datasource type=\"PYEVAL\"") !=
              std::string::npos);

  BOOST_CHECK_EQUAL(skipped[1].tag, "vds");
  BOOST_CHECK_EQUAL(skipped[1].path, "/entry/data/counter");
  BOOST_CHECK_EQUAL(skipped[1].reason, "maps provided by datasources");
  BOOST_CHECK(skipped[1].xml.find("$datasources.countermap") !=
              std::string::npos);

  // the XML of a skipped element can be parsed again
  Node element = Node::from_string(skipped[0].xml);
  BOOST_CHECK(element.get_child_optional("link"));
}

BOOST_AUTO_TEST_CASE(test_create_without_report)
{
  using namespace pni::nexus::xml;
  // skipped elements are not recorded without a collector
  BOOST_CHECK_NO_THROW(create_from_string(root_group, skipped_xml));
  BOOST_CHECK(root_group.nodes.exists("entry"));
}

BOOST_AUTO_TEST_CASE(test_nested_collectors)
{
  using namespace pni::nexus::xml;
  hdf5::node::Group first(root_group, "first");
  hdf5::node::Group second(root_group, "second");
  SkippedObjects outer, inner;
  {
    SkippedObjectsCollector outer_collector(outer);
    {
      SkippedObjectsCollector inner_collector(inner);
      ObjectBuilder(Node::from_string(skipped_xml)).build(first);
    }
    // the outer collector is active again
    ObjectBuilder(Node::from_string(skipped_xml)).build(second);
  }
  BOOST_CHECK_EQUAL(inner.size(), 2u);
  BOOST_CHECK_EQUAL(outer.size(), 2u);
  BOOST_CHECK_EQUAL(inner[0].path, "/first/entry/pixel_mask");
  BOOST_CHECK_EQUAL(outer[0].path, "/second/entry/pixel_mask");

  // no collector afterwards
  hdf5::node::Group third(root_group, "third");
  ObjectBuilder(Node::from_string(skipped_xml)).build(third);
  BOOST_CHECK_EQUAL(inner.size(), 2u);
  BOOST_CHECK_EQUAL(outer.size(), 2u);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
