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
#include <pni/nexus/xml/vds_builder.hpp>
#include <pni/nexus/xml/node.hpp>
#include <pni/nexus/xml/object_builder.hpp>
#include <cstdint>
#include <numeric>
#include <string>
#include <vector>

#if H5_VERSION_GE(1,10,0)

namespace {

const std::string source_file = "vds_builder_source.h5";

void write_source_file()
{
  hdf5::file::File source = hdf5::file::create(
      source_file, hdf5::file::AccessFlags::Truncate);
  hdf5::node::Group root = source.root();

  // 4x3 values 0..11
  std::vector<int32_t> data(12);
  std::iota(data.begin(), data.end(), 0);
  hdf5::node::Dataset(root, hdf5::Path("data"),
                      hdf5::datatype::create<int32_t>(),
                      hdf5::dataspace::Simple({4, 3})).write(data);

  // 2x3 values 100..105
  std::vector<int32_t> other(6);
  std::iota(other.begin(), other.end(), 100);
  hdf5::node::Group entry(root, "entry");
  hdf5::node::Dataset(entry, hdf5::Path("other"),
                      hdf5::datatype::create<int32_t>(),
                      hdf5::dataspace::Simple({2, 3})).write(other);

  // 8 values 0..7
  std::vector<int32_t> line(8);
  std::iota(line.begin(), line.end(), 0);
  hdf5::node::Dataset(root, hdf5::Path("line"),
                      hdf5::datatype::create<int32_t>(),
                      hdf5::dataspace::Simple({8})).write(line);
}

std::vector<int32_t> read_all(const hdf5::node::Dataset &dataset)
{
  std::vector<int32_t> values(dataset.dataspace().size());
  dataset.read(values);
  return values;
}

const std::string vds_xml =
    "<group name=\"entry\" type=\"NXentry\">"
    // maps stacked along the first dimension, shape from the maps
    "<vds name=\"stacked\" type=\"NX_INT32\" units=\"counts\">"
    "<map target=\"vds_builder_source.h5://data\">"
    "<dimensions rank=\"2\"><dim index=\"1\" value=\"2\"/>"
    "<dim index=\"2\" value=\"3\"/></dimensions>"
    "<sourceview><selection rank=\"2\">"
    "<slab index=\"1\" offset=\"0\" block=\"2\"/>"
    "</selection></sourceview>"
    "</map>"
    "<map filename=\"vds_builder_source.h5\" fieldpath=\"data\">"
    "<dimensions rank=\"2\"><dim index=\"1\" value=\"2\"/>"
    "<dim index=\"2\" value=\"3\"/></dimensions>"
    "<sourceview><dimensions rank=\"2\"><dim index=\"1\" value=\"4\"/>"
    "<dim index=\"2\" value=\"3\"/></dimensions>"
    "<selection rank=\"2\"><slab index=\"1\" offset=\"2\" block=\"2\"/>"
    "</selection></sourceview>"
    "</map>"
    "<attribute name=\"long_name\" type=\"NX_CHAR\">stacked data</attribute>"
    "</vds>"
    // a map placed by a slab
    "<vds name=\"slab\" type=\"NX_INT32\">"
    "<dimensions rank=\"2\"><dim index=\"1\" value=\"3\"/>"
    "<dim index=\"2\" value=\"3\"/></dimensions>"
    "<map target=\"vds_builder_source.h5::/entry/other\">"
    "<selection rank=\"2\">"
    "<slab index=\"1\" offset=\"1\" block=\"2\" count=\"1\" stride=\"1\"/>"
    "</selection>"
    "</map>"
    "</vds>"
    // every second element of the source by a slice
    "<vds name=\"sliced\" type=\"NX_INT32\">"
    "<dimensions rank=\"1\"><dim index=\"1\" value=\"4\"/></dimensions>"
    "<map target=\"vds_builder_source.h5://line\">"
    "<sourceview><dimensions rank=\"1\"><dim index=\"1\" value=\"8\"/>"
    "</dimensions><selection rank=\"1\">"
    "<slice index=\"1\" start=\"0\" stop=\"8\" step=\"2\"/>"
    "</selection></sourceview>"
    "</map>"
    "</vds>"
    // a source in the same file
    "<vds name=\"local\" type=\"NX_INT32\">"
    "<map target=\"/local_raw\">"
    "<dimensions rank=\"1\"><dim index=\"1\" value=\"2\"/></dimensions>"
    "</map>"
    "</vds>"
    // 1-D source selections without source dimensions in a 2-D vds
    "<vds name=\"rows\" type=\"NX_INT32\">"
    "<dimensions rank=\"2\"><dim index=\"1\" value=\"2\"/>"
    "<dim index=\"2\" value=\"8\"/></dimensions>"
    "<map target=\"vds_builder_source.h5://line\">"
    "<sourceview><selection rank=\"1\">"
    "<slice index=\"1\" start=\"0\" stop=\"8\"/>"
    "</selection></sourceview></map>"
    "<map target=\"vds_builder_source.h5://line\">"
    "<sourceview><selection rank=\"1\">"
    "<slab index=\"1\" offset=\"0\" block=\"8\"/>"
    "</selection></sourceview></map>"
    "</vds>"
    // a slice without stop in a vds without dimensions
    "<vds name=\"open_slice\" type=\"NX_INT32\">"
    "<map target=\"vds_builder_source.h5://line\">"
    "<selection rank=\"1\"><slice index=\"1\" start=\"2\"/></selection>"
    "<sourceview><dimensions rank=\"1\"><dim index=\"1\" value=\"8\"/>"
    "</dimensions></sourceview></map>"
    "</vds>"
    // a map filled during the scan
    "<vds name=\"dynamic\" type=\"NX_INT32\">"
    "<dimensions rank=\"2\"/>"
    "<map>$datasources.mymap<strategy mode=\"STEP\"/></map>"
    "</vds>"
    "</group>";

} // anonymous namespace

struct VirtualFieldBuilderFixture
{
    hdf5::file::File file;
    hdf5::node::Group root_group;

    VirtualFieldBuilderFixture()
    {
      write_source_file();
      file = hdf5::file::create("vds_builder_test.nxs",
                                hdf5::file::AccessFlags::Truncate);
      root_group = file.root();

      std::vector<int32_t> local = {7, 8};
      hdf5::node::Dataset(root_group, hdf5::Path("local_raw"),
                          hdf5::datatype::create<int32_t>(),
                          hdf5::dataspace::Simple({2})).write(local);

      pni::nexus::xml::Node n = pni::nexus::xml::Node::from_string(vds_xml);
      pni::nexus::xml::ObjectBuilder builder(n);
      builder.build(root_group);
    }
};

BOOST_AUTO_TEST_SUITE(NexusXMLTest)
BOOST_AUTO_TEST_SUITE(VirtualFieldBuilderTest)

BOOST_FIXTURE_TEST_SUITE(TestVirtualFields, VirtualFieldBuilderFixture)

BOOST_AUTO_TEST_CASE(test_stacked_maps)
{
  hdf5::node::Dataset dataset = hdf5::node::get_node(root_group,
                                                     "/entry/stacked");
  BOOST_CHECK(dataset.creation_list().layout() ==
              hdf5::property::DatasetLayout::Virtual);
  hdf5::dataspace::Simple space(dataset.dataspace());
  BOOST_CHECK(space.current_dimensions() == hdf5::Dimensions({4, 3}));
  std::vector<int32_t> expected(12);
  std::iota(expected.begin(), expected.end(), 0);
  BOOST_CHECK(read_all(dataset) == expected);
}

BOOST_AUTO_TEST_CASE(test_attributes)
{
  hdf5::node::Dataset dataset = hdf5::node::get_node(root_group,
                                                     "/entry/stacked");
  std::string units;
  dataset.attributes["units"].read(units);
  BOOST_CHECK_EQUAL(units, "counts");
  BOOST_CHECK(dataset.attributes.exists("long_name"));
}

BOOST_AUTO_TEST_CASE(test_slab_selection)
{
  hdf5::node::Dataset dataset = hdf5::node::get_node(root_group,
                                                     "/entry/slab");
  hdf5::dataspace::Simple space(dataset.dataspace());
  BOOST_CHECK(space.current_dimensions() == hdf5::Dimensions({3, 3}));
  std::vector<int32_t> expected = {0, 0, 0,
                                   100, 101, 102,
                                   103, 104, 105};
  BOOST_CHECK(read_all(dataset) == expected);
}

BOOST_AUTO_TEST_CASE(test_slice_selection)
{
  hdf5::node::Dataset dataset = hdf5::node::get_node(root_group,
                                                     "/entry/sliced");
  std::vector<int32_t> expected = {0, 2, 4, 6};
  BOOST_CHECK(read_all(dataset) == expected);
}

BOOST_AUTO_TEST_CASE(test_lower_rank_source_selection)
{
  // the 1-D source selections fill the rows of the 2-D vds
  hdf5::node::Dataset dataset = hdf5::node::get_node(root_group,
                                                     "/entry/rows");
  hdf5::dataspace::Simple space(dataset.dataspace());
  BOOST_CHECK(space.current_dimensions() == hdf5::Dimensions({2, 8}));
  std::vector<int32_t> expected = {0, 1, 2, 3, 4, 5, 6, 7,
                                   0, 1, 2, 3, 4, 5, 6, 7};
  BOOST_CHECK(read_all(dataset) == expected);
}

BOOST_AUTO_TEST_CASE(test_slice_without_stop)
{
  // the slice starts at 2 and ends after the 8 source elements
  hdf5::node::Dataset dataset = hdf5::node::get_node(root_group,
                                                     "/entry/open_slice");
  hdf5::dataspace::Simple space(dataset.dataspace());
  BOOST_CHECK(space.current_dimensions() == hdf5::Dimensions({10}));
  std::vector<int32_t> expected = {0, 0, 0, 1, 2, 3, 4, 5, 6, 7};
  BOOST_CHECK(read_all(dataset) == expected);
}

BOOST_AUTO_TEST_CASE(test_same_file)
{
  hdf5::node::Dataset dataset = hdf5::node::get_node(root_group,
                                                     "/entry/local");
  std::vector<int32_t> expected = {7, 8};
  BOOST_CHECK(read_all(dataset) == expected);
}

BOOST_AUTO_TEST_CASE(test_dynamic_maps)
{
  // maps with datasources are filled during the scan
  hdf5::node::Group entry = root_group.nodes["entry"];
  BOOST_CHECK(!entry.nodes.exists("dynamic"));
}

BOOST_AUTO_TEST_CASE(test_element_mismatch)
{
  // the source selection has 4 elements, the block 6
  pni::nexus::xml::Node n = pni::nexus::xml::Node::from_string(
      "<vds name=\"mismatch\" type=\"NX_INT32\">"
      "<map target=\"vds_builder_source.h5://data\">"
      "<dimensions rank=\"2\"><dim index=\"1\" value=\"2\"/>"
      "<dim index=\"2\" value=\"3\"/></dimensions>"
      "<sourceview><dimensions rank=\"2\"><dim index=\"1\" value=\"4\"/>"
      "<dim index=\"2\" value=\"3\"/></dimensions>"
      "<selection rank=\"2\">"
      "<slab index=\"1\" offset=\"0\" block=\"2\"/>"
      "<slab index=\"2\" offset=\"0\" block=\"2\"/>"
      "</selection></sourceview>"
      "</map></vds>");
  pni::nexus::xml::VirtualFieldBuilder builder(
      pni::nexus::xml::Node(n.get_child("vds")));
  BOOST_CHECK_THROW(builder.build(root_group), std::runtime_error);
  BOOST_CHECK(!root_group.nodes.exists("mismatch"));
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_CASE(test_shape_slice_without_stop)
{
  // a slice without stop ends after the source block in shape() and build()
  pni::nexus::xml::Node n = pni::nexus::xml::Node::from_string(
      "<vds name=\"data\" type=\"NX_INT32\">"
      "<map filename=\"a.h5\">"
      "<selection rank=\"1\"><slice index=\"1\" start=\"2\"/></selection>"
      "<sourceview><dimensions rank=\"1\"><dim index=\"1\" value=\"8\"/>"
      "</dimensions></sourceview></map>"
      "</vds>");
  pni::nexus::xml::VirtualFieldBuilder builder(
      pni::nexus::xml::Node(n.get_child("vds")));
  BOOST_CHECK(builder.shape() == hdf5::Dimensions({10}));
}

BOOST_AUTO_TEST_CASE(test_static_and_shape)
{
  pni::nexus::xml::Node stacked = pni::nexus::xml::Node::from_string(
      "<vds name=\"data\" type=\"NX_INT32\">"
      "<dimensions rank=\"2\"><dim index=\"1\" value=\"$datasources.n\"/>"
      "<dim index=\"2\" value=\"5\"/></dimensions>"
      "<map filename=\"a.h5\"><dimensions rank=\"2\">"
      "<dim index=\"1\" value=\"3\"/><dim index=\"2\" value=\"5\"/>"
      "</dimensions></map>"
      "<map filename=\"b.h5\"><dimensions rank=\"2\">"
      "<dim index=\"1\" value=\"4\"/><dim index=\"2\" value=\"5\"/>"
      "</dimensions></map>"
      "</vds>");
  pni::nexus::xml::VirtualFieldBuilder builder(
      pni::nexus::xml::Node(stacked.get_child("vds")));
  BOOST_CHECK(builder.is_static());
  BOOST_CHECK(builder.shape() == hdf5::Dimensions({7, 5}));

  pni::nexus::xml::Node dynamic = pni::nexus::xml::Node::from_string(
      "<vds name=\"data\" type=\"NX_INT32\">"
      "<map><datasource type=\"CLIENT\" name=\"map\"/></map>"
      "</vds>");
  BOOST_CHECK(!pni::nexus::xml::VirtualFieldBuilder(
      pni::nexus::xml::Node(dynamic.get_child("vds"))).is_static());

  pni::nexus::xml::Node empty = pni::nexus::xml::Node::from_string(
      "<vds name=\"data\" type=\"NX_INT32\"/>");
  BOOST_CHECK(!pni::nexus::xml::VirtualFieldBuilder(
      pni::nexus::xml::Node(empty.get_child("vds"))).is_static());
}

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()

#endif
