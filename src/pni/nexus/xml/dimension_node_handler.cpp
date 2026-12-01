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
// Created on: Dec 13, 2017
//

#include <pni/nexus/xml/dimension_node_handler.hpp>

namespace pni {
namespace nexus {
namespace xml {


bool operator<(const IndexValue &lhs,const IndexValue &rhs)
{
  return lhs.first<rhs.first;
}

hdf5::Dimensions::value_type DimensionNodeHandler::unknown_length()
{
  return H5S_UNLIMITED;
}

hdf5::Dimensions DimensionNodeHandler::dimensions(const Node &node,
                                                  bool unknown_allowed)
{
  size_t rank = ParserType()(node.attribute("rank").str_data());
  IndexValueVector index_values;
  for(auto value: node)
    if(value.first == "dim")
      index_values.push_back(index_value_from_node(value.second,
                                                   unknown_allowed));

  if (rank > 0 && index_values.size() == 0){
    // a rank without dim tags: all lengths are unknown if allowed (they
    // become extendible), otherwise an empty first dimension
    for(size_t rk = 0; rk != rank; rk++)
      index_values.push_back({rk, unknown_allowed ? unknown_length() :
                                  (rk == 0 ? 0 : 1)});
  }
  else if(rank != index_values.size())
  {
    std::stringstream ss;
    ss<<"Number of dim elements ("<<index_values.size()<<") does not match "
      <<"dimension rank ("<<rank<<")!";
    throw std::runtime_error(ss.str());
  }

  std::sort(index_values.begin(),index_values.end());
  hdf5::Dimensions dimensions;
  std::transform(index_values.begin(),index_values.end(),
                 std::back_inserter(dimensions),
                 [](const IndexValue &value) { return value.second; });

  if(dimensions.empty())
  {
    std::stringstream ss;
    ss<<"Valid dimensions tag without content!";
    throw std::runtime_error(ss.str());
  }

  return dimensions;
}


//------------------------------------------------------------------------
IndexValue DimensionNodeHandler::index_value_from_node(const Node &dim_node,
                                                      bool unknown_allowed)
{
  ParserType p;
  Node index_attribute = dim_node.attribute("index");
  auto index = p(index_attribute.str_data());
  if(unknown_allowed)
  {
    // the value can be missing or provided by a datasource
    if(!dim_node.has_attribute("value"))
      return {index, unknown_length()};
    try
    {
      return {index, p(dim_node.attribute("value").str_data())};
    }
    catch(...)
    {
      return {index, unknown_length()};
    }
  }
  Node value_attribute = dim_node.attribute("value");

  return {index, p(value_attribute.str_data())};
}

} // namespace xml
} // namespace nexus
} // namespace pni
