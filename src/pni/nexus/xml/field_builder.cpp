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
// Author: Eugen Wintersberger <eugen.wintersberger@desy.de>
// Created on: Dec 11, 2017
//

#include <h5cpp/hdf5.hpp>
#include <pni/nexus/xml/field_builder.hpp>
#include <pni/nexus/xml/node.hpp>
#include <pni/nexus/xml/dialect.hpp>
#include <pni/nexus/xml/dimension_node_handler.hpp>
#include <algorithm>
#include <pni/arrays.hpp>
#include <pni/types.hpp>

namespace pni {
namespace nexus {
namespace xml {


hdf5::dataspace::Simple FieldBuilder::construct_dataspace() const
{
  // dimensions without numeric lengths are extendible
  hdf5::dataspace::Simple space = dataspace_builder_.build_extendible();
  hdf5::Dimensions current_dimensions = space.current_dimensions();
  hdf5::Dimensions max_dimensions = space.maximum_dimensions();
  max_dimensions.front() = H5S_UNLIMITED;
  space.dimensions(current_dimensions,max_dimensions);
  return space;
}

hdf5::dataspace::Simple FieldBuilder::construct_empty_dataspace() const
{
  hdf5::dataspace::Simple space({0},{1});
  hdf5::Dimensions current_dimensions = space.current_dimensions();
  hdf5::Dimensions max_dimensions(current_dimensions);
  max_dimensions.front() = H5S_UNLIMITED;
  space.dimensions(current_dimensions,max_dimensions);
  return space;
}


FieldBuilder::FieldBuilder(const Node &xml_node):
    ObjectBuilder(xml_node),
    dataspace_builder_(xml_node),
    datatype_builder_(xml_node),
    dcpl_builder_(xml_node),
    writer_(xml_node)
{}

template<typename ElementT>
std::vector<ElementT> read_data(const Node &xml_node)
{

}

namespace {

//!
//! true for fields with data provided by datasources
//!
bool has_datasource(const Node &field)
{
  return field.get_child_optional("datasource") ||
      field.str_data().find("$datasources.") != std::string::npos;
}

//!
//! true for STEP fields with datasources, which get a growing dimension
//! in the NeXus Data Writer
//!
bool is_growing_step_field(const Node &field, size_t &grows)
{
  grows = 1;
  auto has_strategy_node = field.get_child_optional("strategy");
  if(!has_strategy_node)
    return false;
  Node strategy(has_strategy_node.get());
  if(!strategy.has_attribute("mode") ||
     strategy.attribute("mode").str_data() != "STEP")
    return false;

  if(!has_datasource(field))
    return false;

  if(strategy.has_attribute("grows"))
  {
    try
    {
      grows = std::max<size_t>(1, strategy.attribute("grows").data<size_t>());
    }
    catch(...)
    {
      grows = 1;
    }
  }
  return true;
}

} // anonymous namespace

hdf5::dataspace::Simple FieldBuilder::construct_growing_dataspace(
    size_t grows, hdf5::Dimensions &chunk) const
{
  // as the NeXus Data Writer: a growing dimension of length 0 is inserted
  // at the grows position, all dimensions are unlimited
  hdf5::Dimensions current_dimensions;
  if(node().get_child_optional("dimensions"))
    current_dimensions = dataspace_builder_.extendible_dimensions();
  for(auto &length: current_dimensions)
    if(length == DimensionNodeHandler::unknown_length())
      length = 0;
  size_t position = std::min(grows - 1, current_dimensions.size());
  current_dimensions.insert(current_dimensions.begin() + position, 0);
  hdf5::Dimensions max_dimensions(current_dimensions.size(), H5S_UNLIMITED);

  chunk = current_dimensions;
  for(auto &length: chunk)
    if(length == 0)
      length = 1;
  auto has_chunk_node = node().get_child_optional("chunk");
  if(has_chunk_node)
  {
    // the chunk can omit the growing dimension, it gets 1 at the
    // grows position
    hdf5::Dimensions user_chunk =
        DimensionNodeHandler::dimensions(Node(has_chunk_node.get()));
    if(user_chunk.size() + 1 == current_dimensions.size())
      user_chunk.insert(user_chunk.begin() + position, 1);
    if(user_chunk.size() == current_dimensions.size() &&
       std::find(user_chunk.begin(), user_chunk.end(), 0) == user_chunk.end())
      chunk = user_chunk;
  }
  return hdf5::dataspace::Simple(current_dimensions, max_dimensions);
}


void FieldBuilder::build(const hdf5::node::Node &parent) const
{
  using namespace hdf5;
  using namespace pni;
  //construct the field object
  std::string    field_name  = node().name();

  try{
    const hdf5::node::Group & parent_group = dynamic_cast<const hdf5::node::Group &>(parent);
    if(parent_group.nodes.exists(field_name)){
      std::stringstream ss;
      ss << "The '" << field_name << "' field at '" << parent.link().path() << "' already exists";
      throw std::runtime_error(ss.str());
    }
  }
  catch(const std::bad_cast&){
    std::stringstream ss;
    ss << "The '" << parent.link().path() << "' node is not of the Group type";
    throw std::runtime_error(ss.str());
  }

  property::LinkCreationList lcpl;
  hdf5::property::DatasetCreationList dcpl;
  hdf5::datatype::Datatype datatype = datatype_builder_.build();
  hdf5::dataspace::Dataspace dataspace = hdf5::dataspace::Scalar();

  bool is_string = ((datatype.get_class() == hdf5::datatype::Class::VarLength)
		    ||
		    (datatype.get_class() == hdf5::datatype::Class::String));

  auto has_dimension_node = node().get_child_optional("dimensions");
  if( (!is_string) || has_dimension_node)
  {
    dcpl = dcpl_builder_.build();
    if(has_dimension_node){
      dataspace = construct_dataspace();
    }
    else {
      dataspace = construct_empty_dataspace();
    }
  }
  size_t grows = 1;
  if(DialectScope::current() == Dialect::NEXDATAS &&
     is_growing_step_field(node(), grows))
  {
    hdf5::Dimensions chunk;
    dcpl = dcpl_builder_.build();
    dataspace = construct_growing_dataspace(grows, chunk);
    dcpl.chunk(chunk);
  }
  hdf5::node::Dataset dataset(parent,field_name,datatype,dataspace,lcpl,dcpl);

  const auto & attributes = node().get_child("<xmlattr>");

  for(const boost::property_tree::ptree::value_type &v: attributes){
    auto name =  v.first.data();
    if(strcmp(name, "name") == 0)
      continue;

    write_tag_attribute(dataset, name, node().attribute(name).str_data());
  }

  //need to handle data if available, the data of fields with datasources
  //of the NeXus Data Writer are written later
  if(DialectScope::current() != Dialect::NEXDATAS || !has_datasource(node()))
    writer_.write(dataset);


  //process remaining optional attributes
  ObjectBuilder builder(node());
  builder.build(dataset);
}

} // namespace xml
} // namespace nexus
} // namespace pni
