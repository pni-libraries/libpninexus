//
// (c) Copyright 2017 DESY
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
//         Eugen Wintersberger <eugen.wintersberger@desy.de>
//         Jan Kotanski <jan.kotanski@desy.de>
// Created on: Dec 11, 2017

#include <boost/test/unit_test.hpp>
#include <h5cpp/hdf5.hpp>
#include <pni/nexus/xml/field_builder.hpp>
#include <pni/nexus/xml/node.hpp>
#include <pni/nexus/xml/object_builder.hpp>
#include <pni/nexus/algorithms.hpp>

using namespace pni::nexus;

struct FieldBuilderFixture
{
    hdf5::file::File file;
    hdf5::node::Group root_group;
    hdf5::node::Dataset dataset;
    hdf5::dataspace::Dataspace dataspace;
    hdf5::datatype::Datatype datatype;
    hdf5::property::DatasetCreationList dcpl;
    hdf5::attribute::Attribute attr;
    hdf5::datatype::String string_type;

    FieldBuilderFixture()
    {
      using namespace pni;
      using pni::type_id_t;
      file = hdf5::file::create("field_builder_test.nxs",
                                hdf5::file::AccessFlags::Truncate);
      root_group = file.root();

      nexus::xml::Node n = nexus::xml::Node::from_file("field/input.xml");
      nexus::xml::ObjectBuilder builder(n);
      builder.build(root_group);


    }
};

BOOST_AUTO_TEST_SUITE(NexusXMLTest)
BOOST_AUTO_TEST_SUITE(FieldBuilderTest)

// simple structure creation without data

BOOST_FIXTURE_TEST_SUITE(TestConstructionWithoutData,FieldBuilderFixture)

BOOST_AUTO_TEST_CASE(test_scalar_fields)
{
  using namespace pni;
  using pni::type_id_t;

  dataset = hdf5::node::get_node(root_group,"/scalar_fields/uint8_field");
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::UInt8);
  dataspace = dataset.dataspace();
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(dataspace.size() == 0);

  dataset = hdf5::node::get_node(root_group,"/scalar_fields/uint16_field");
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::UInt16);
  dataspace = dataset.dataspace();
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(dataspace.size() == 1);
  uint16_t data;
  dataset.read(data);
  BOOST_CHECK(data == 23);

  dataset = hdf5::node::get_node(root_group,"/scalar_fields/uint32_field");
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::UInt32);
  dataspace = dataset.dataspace();
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(dataspace.size() == 0);

  dataset = hdf5::node::get_node(root_group,"/scalar_fields/uint64_field");
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::UInt64);
  dataspace = dataset.dataspace();
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(dataspace.size() == 0);

  dataset = hdf5::node::get_node(root_group,"/scalar_fields/int8_field");
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::Int8);
  dataspace = dataset.dataspace();
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(dataspace.size() == 0);

  dataset = hdf5::node::get_node(root_group,"/scalar_fields/int16_field");
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::Int16);
  dataspace = dataset.dataspace();
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(dataspace.size() == 0);

  dataset = hdf5::node::get_node(root_group,"/scalar_fields/int32_field");
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::Int32);
  dataspace = dataset.dataspace();
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(dataspace.size() == 0);

  dataset = hdf5::node::get_node(root_group,"/scalar_fields/int64_field");
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::Int64);
  dataspace = dataset.dataspace();
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(dataspace.size() == 0);

  dataset = hdf5::node::get_node(root_group,"/scalar_fields/float32_field");
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::Float32);
  dataspace = dataset.dataspace();
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(dataspace.size() == 0);

  dataset = hdf5::node::get_node(root_group,"/scalar_fields/float64_field");
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::Float64);
  dataspace = dataset.dataspace();
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(dataspace.size() == 0);

  dataset = hdf5::node::get_node(root_group,"/scalar_fields/float64_field");
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::Float64);
  dataspace = dataset.dataspace();
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(dataspace.size() == 0);

  dataset = hdf5::node::get_node(root_group,"/scalar_fields/string_field");
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::String);
  dataspace = dataset.dataspace();
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Scalar);
  BOOST_CHECK(dataspace.size() == 1);
  std::string sdata;
  dataset.read(sdata);
  BOOST_CHECK(sdata == std::string("hello"));

  BOOST_CHECK(dataset.attributes.exists("type"));
  BOOST_CHECK_NO_THROW(attr = dataset.attributes["type"]);
  BOOST_CHECK(attr.datatype()==hdf5::datatype::create<std::string>());
  BOOST_CHECK_NO_THROW(string_type = attr.datatype() );
  BOOST_CHECK(string_type.encoding()==hdf5::datatype::CharacterEncoding::UTF8);

  std::string adata;
  attr.read(adata);
  BOOST_CHECK(adata == "string");
  auto adataspace = attr.dataspace();
  BOOST_CHECK(adataspace.type() == hdf5::dataspace::Type::Scalar);

  dataset = hdf5::node::get_node(root_group,"/scalar_fields/bool_field");
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::EBool);
  dataspace = dataset.dataspace();
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(dataspace.size() == 1);
  BOOST_CHECK(dataset.datatype()==hdf5::datatype::create<hdf5::datatype::EBool>());
  bool bdata;
  dataset.read(bdata);
  BOOST_CHECK(bdata == true);
}

BOOST_AUTO_TEST_CASE(test_multidim_fields)
{
  using namespace pni;
  using pni::type_id_t;

  dataset = hdf5::node::get_node(root_group,"/multidim_field/matrix");
  dataspace = dataset.dataspace();
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::Float32);
  BOOST_CHECK(dataspace.size() == 4);
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(dataset.creation_list().layout() == hdf5::property::DatasetLayout::Chunked);

  dataset = hdf5::node::get_node(root_group,"/multidim_field/string_list");
  dataspace = dataset.dataspace();
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::String);
  BOOST_CHECK(dataspace.size() == 2);
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(dataset.creation_list().layout() == hdf5::property::DatasetLayout::Chunked);

  // dataset.extent(0,1);
  auto size = dataset.dataspace().size();
  hdf5::dataspace::Hyperslab selection{{0},{1},{1},{1}};
  selection.offset(0, size - 1);
  std::string value  = "My string";
  dataset.write(value, selection);
  dataset = hdf5::node::get_node(root_group,"/multidim_field/empty_string_list");

  dataspace = dataset.dataspace();
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::String);
  BOOST_CHECK(dataspace.size() == 0);
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(dataset.creation_list().layout() == hdf5::property::DatasetLayout::Chunked);

  dataset = hdf5::node::get_node(root_group,"/multidim_field/data");
  dataspace = dataset.dataspace();
  BOOST_CHECK(nexus::get_type_id(dataset) == type_id_t::UInt16);
  BOOST_CHECK(dataspace.size() == 0);
  BOOST_CHECK(dataspace.type() == hdf5::dataspace::Type::Simple);
  BOOST_CHECK(dataset.creation_list().layout() == hdf5::property::DatasetLayout::Chunked);
}



BOOST_AUTO_TEST_SUITE_END()

// now we have to test creation with data

BOOST_AUTO_TEST_SUITE(TestConstructionWithData)

BOOST_AUTO_TEST_SUITE_END()




struct UnknownDimensionsFixture
{
    hdf5::file::File file;
    hdf5::node::Group root_group;

    UnknownDimensionsFixture()
    {
      file = hdf5::file::create("field_builder_unknown_test.nxs",
                                hdf5::file::AccessFlags::Truncate);
      root_group = file.root();
      // fields of the NeXus Data Writer with dimensions provided
      // by datasources or without lengths
      pni::nexus::xml::Node n = pni::nexus::xml::Node::from_string(
          "<group name=\"entry\" type=\"NXentry\">"
          "<field name=\"spectrum\" type=\"NX_FLOAT64\">"
          "<dimensions rank=\"1\"><dim index=\"1\">"
          "<datasource type=\"CLIENT\" name=\"size\"/></dim></dimensions>"
          "<strategy mode=\"STEP\"/></field>"
          "<field name=\"image\" type=\"NX_UINT16\">"
          "<dimensions rank=\"2\">"
          "<dim index=\"1\" value=\"$datasources.height\"/>"
          "<dim index=\"2\" value=\"20\"/></dimensions></field>"
          "<field name=\"rank_only\" type=\"NX_UINT16\">"
          "<dimensions rank=\"3\"/></field>"
          "<field name=\"known\" type=\"NX_INT32\">"
          "<dimensions rank=\"2\">"
          "<dim index=\"1\" value=\"4\"/>"
          "<dim index=\"2\" value=\"5\"/></dimensions></field>"
          "</group>");
      pni::nexus::xml::ObjectBuilder builder(n);
      builder.build(root_group);
    }
};

BOOST_FIXTURE_TEST_SUITE(TestUnknownDimensions,UnknownDimensionsFixture)

BOOST_AUTO_TEST_CASE(test_unknown_lengths)
{
  hdf5::node::Dataset dataset = hdf5::node::get_node(root_group,
                                                     "/entry/spectrum");
  hdf5::dataspace::Simple space(dataset.dataspace());
  BOOST_CHECK(space.current_dimensions() == hdf5::Dimensions({0}));
  BOOST_CHECK(space.maximum_dimensions() ==
              hdf5::Dimensions({H5S_UNLIMITED}));
  BOOST_CHECK(dataset.creation_list().chunk() == hdf5::Dimensions({1}));

  dataset = hdf5::node::get_node(root_group, "/entry/image");
  space = hdf5::dataspace::Simple(dataset.dataspace());
  BOOST_CHECK(space.current_dimensions() == hdf5::Dimensions({0, 20}));
  BOOST_CHECK(space.maximum_dimensions() ==
              hdf5::Dimensions({H5S_UNLIMITED, 20}));
  BOOST_CHECK(dataset.creation_list().chunk() == hdf5::Dimensions({1, 20}));
}

BOOST_AUTO_TEST_CASE(test_rank_only)
{
  // a rank without dim tags: all dimensions are extendible
  hdf5::node::Dataset dataset = hdf5::node::get_node(root_group,
                                                     "/entry/rank_only");
  hdf5::dataspace::Simple space(dataset.dataspace());
  BOOST_CHECK(space.current_dimensions() == hdf5::Dimensions({0, 0, 0}));
  BOOST_CHECK(space.maximum_dimensions() ==
              hdf5::Dimensions(3, H5S_UNLIMITED));
  BOOST_CHECK(dataset.creation_list().chunk() == hdf5::Dimensions({1, 1, 1}));
  // images can be appended
  dataset.extent(hdf5::Dimensions({2, 4, 5}));
  BOOST_CHECK(hdf5::dataspace::Simple(dataset.dataspace()).current_dimensions()
              == hdf5::Dimensions({2, 4, 5}));
}

BOOST_AUTO_TEST_CASE(test_known_lengths)
{
  // fields with known lengths are not changed
  hdf5::node::Dataset dataset = hdf5::node::get_node(root_group,
                                                     "/entry/known");
  hdf5::dataspace::Simple space(dataset.dataspace());
  BOOST_CHECK(space.current_dimensions() == hdf5::Dimensions({4, 5}));
  BOOST_CHECK(space.maximum_dimensions() ==
              hdf5::Dimensions({H5S_UNLIMITED, 5}));
  BOOST_CHECK(dataset.creation_list().chunk() == hdf5::Dimensions({1, 5}));
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
