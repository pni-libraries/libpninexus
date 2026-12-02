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
// Author: Jan Kotanski <jan.kotanski@desy.de>
// Created on: Nov 30, 2026
//

#include <h5cpp/hdf5.hpp>
#include <pni/nexus/xml/vds_builder.hpp>
#include <pni/nexus/xml/dimension_node_handler.hpp>
#include <pni/nexus/xml/node.hpp>
#include <pni/nexus/xml/skipped_objects.hpp>
#include <pni/nexus/xml/dialect.hpp>
#include <algorithm>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace pni {
namespace nexus {
namespace xml {

namespace {

using Size = hdf5::Dimensions::value_type;

Size unknown()
{
  return DimensionNodeHandler::unknown_length();
}

//!
//! selection of a single dimension: the whole dimension, a slab
//! (offset, block, count, stride) or a slice (start, stop, step)
//!
struct DimensionSelection
{
  enum class Kind { All, Slab, Slice };
  Kind kind = Kind::All;
  Size offset = 0;
  Size block = 1;
  Size count = 1;
  Size stride = 1;
  Size start = 0;
  Size stop = 0;
  Size step = 1;
  bool has_stop = false;
};

using Selection = std::vector<DimensionSelection>;

//!
//! hyperslab parameters
//!
struct Slab
{
  hdf5::Dimensions offset;
  hdf5::Dimensions block;
  hdf5::Dimensions count;
  hdf5::Dimensions stride;

  Size elements() const
  {
    Size size = 1;
    for(size_t index = 0; index != block.size(); ++index)
      size *= block[index] * count[index];
    return size;
  }

  Size end(size_t index) const
  {
    if(!count[index] || !block[index])
      return offset[index];
    return offset[index] + stride[index] * (count[index] - 1) + block[index];
  }

  hdf5::dataspace::Hyperslab hyperslab() const
  {
    return hdf5::dataspace::Hyperslab(offset, block, count, stride);
  }
};

//!
//! description of a map tag
//!
struct MapDescription
{
  std::string filename = ".";
  std::string fieldpath = "/data";
  hdf5::Dimensions shape;
  bool has_selection = false;
  Selection selection;
  hdf5::Dimensions source_shape;
  bool has_source_selection = false;
  Selection source_selection;
  //! rank of the source given by the rank attribute of its selection
  Size source_rank = 0;
};

bool known(const hdf5::Dimensions &dimensions)
{
  if(dimensions.empty())
    return false;
  return std::find(dimensions.begin(), dimensions.end(), unknown())
         == dimensions.end();
}

bool contains_datasource(const boost::property_tree::ptree &tree)
{
  const std::string &data = tree.data();
  if(data.find("$datasources.") != std::string::npos ||
     data.find("$var.") != std::string::npos)
    return true;
  for(const auto &child: tree)
  {
    if(child.first == "datasource")
      return true;
    if(contains_datasource(child.second))
      return true;
  }
  return false;
}

bool attribute_size(const Node &node, const std::string &name, Size &value)
{
  if(!node.has_attribute(name))
    return false;
  std::string data = node.attribute(name).str_data();
  if(data.empty())
    return false;
  value = ParserType()(data);
  return true;
}

//!
//! dimensions of a dimensions tag, unknown lengths are unknown()
//!
//! A dimensions tag with a rank only gives unknown lengths. An empty
//! result means that the tag is missing.
//!
hdf5::Dimensions read_dimensions(const Node &parent)
{
  auto has_dimensions = parent.get_child_optional("dimensions");
  if(!has_dimensions)
    return hdf5::Dimensions();
  Node dimensions(has_dimensions.get());

  bool has_dim = false;
  for(const auto &child: dimensions)
    if(child.first == "dim")
      has_dim = true;

  if(!has_dim)
  {
    Size rank = 0;
    attribute_size(dimensions, "rank", rank);
    return hdf5::Dimensions(rank, unknown());
  }
  return DimensionNodeHandler::dimensions(dimensions, true);
}

//!
//! selection of a selection tag with slab and slice tags
//!
//! Indices are 1-based as in the NeXus Data Writer, they are 0-based if
//! one of them is 0.
//!
Selection read_selection(const Node &parent, size_t rank, bool &present)
{
  present = false;
  auto has_selection = parent.get_child_optional("selection");
  if(!has_selection)
    return Selection();
  Node selection(has_selection.get());

  std::vector<std::pair<Size, DimensionSelection>> entries;
  for(const auto &child: selection)
  {
    if(child.first != "slab" && child.first != "slice")
      continue;
    Node entry(child.second);
    Size index = 0;
    if(!attribute_size(entry, "index", index))
      throw std::runtime_error("The '" + child.first +
                               "' tag does not provide an index!");
    DimensionSelection dimension;
    if(child.first == "slab")
    {
      dimension.kind = DimensionSelection::Kind::Slab;
      attribute_size(entry, "offset", dimension.offset);
      attribute_size(entry, "block", dimension.block);
      attribute_size(entry, "count", dimension.count);
      attribute_size(entry, "stride", dimension.stride);
      if(!dimension.stride)
        dimension.stride = 1;
    }
    else
    {
      dimension.kind = DimensionSelection::Kind::Slice;
      attribute_size(entry, "start", dimension.start);
      dimension.has_stop = attribute_size(entry, "stop", dimension.stop);
      attribute_size(entry, "step", dimension.step);
      if(!dimension.step)
        dimension.step = 1;
    }
    entries.push_back({index, dimension});
  }
  if(entries.empty())
    return Selection();
  present = true;

  bool zero_based = std::any_of(
      entries.begin(), entries.end(),
      [](const std::pair<Size, DimensionSelection> &entry)
      { return entry.first == 0; });
  for(const auto &entry: entries)
  {
    size_t position = zero_based ? entry.first : entry.first - 1;
    rank = std::max(rank, position + 1);
  }
  // the rank attribute of the selection tag gives at least its rank
  Size declared_rank = 0;
  if(attribute_size(selection, "rank", declared_rank))
    rank = std::max<size_t>(rank, declared_rank);
  Selection result(rank);
  for(const auto &entry: entries)
    result[zero_based ? entry.first : entry.first - 1] = entry.second;
  return result;
}

//!
//! splits the target of a map into the file name and the dataset path,
//! as the NeXus Data Writer does
//!
void read_target(std::string target, std::string &filename,
                 std::string &fieldpath)
{
  if(target.compare(0, 8, "h5file:/") == 0)
    target = target.substr(8);
  size_t position = target.find("::");
  if(position != std::string::npos)
  {
    filename = target.substr(0, position);
    fieldpath = target.substr(position + 2);
    return;
  }
  position = target.find(":/");
  if(position != std::string::npos)
  {
    filename = target.substr(0, position);
    fieldpath = target.substr(position + 2);
    return;
  }
  fieldpath = target;
}

MapDescription read_map(const Node &map)
{
  MapDescription description;
  if(map.has_attribute("filename"))
    description.filename = map.attribute("filename").str_data();
  if(map.has_attribute("fieldpath"))
    description.fieldpath = map.attribute("fieldpath").str_data();
  if(map.has_attribute("target"))
    read_target(map.attribute("target").str_data(),
                description.filename, description.fieldpath);
  if(description.filename.empty())
    description.filename = ".";
  if(description.fieldpath.empty())
    description.fieldpath = "/data";
  if(description.fieldpath.front() != '/')
    description.fieldpath = "/" + description.fieldpath;

  description.shape = read_dimensions(map);
  description.selection = read_selection(map, description.shape.size(),
                                         description.has_selection);

  auto has_sourceview = map.get_child_optional("sourceview");
  if(has_sourceview)
  {
    Node sourceview(has_sourceview.get());
    description.source_shape = read_dimensions(sourceview);
    description.source_selection = read_selection(
        sourceview, description.source_shape.size(),
        description.has_source_selection);
    auto has_selection = sourceview.get_child_optional("selection");
    if(has_selection)
      attribute_size(Node(has_selection.get()), "rank",
                     description.source_rank);
  }
  return description;
}

std::vector<MapDescription> read_maps(const Node &vds)
{
  std::vector<MapDescription> maps;
  for(const auto &child: vds)
    if(child.first == "map")
      maps.push_back(read_map(Node(child.second)));
  return maps;
}

//!
//! adds leading dimensions of length 1 up to the rank
//!
hdf5::Dimensions expand(hdf5::Dimensions dimensions, size_t rank)
{
  while(dimensions.size() < rank)
    dimensions.insert(dimensions.begin(), 1);
  return dimensions;
}

//!
//! hyperslab of a selection
//!
//! The extent gives the lengths of dimensions without a selection and
//! the stop of slices without a stop.
//!
Slab make_slab(const Selection &selection, const hdf5::Dimensions &extent,
               const std::string &what)
{
  Slab slab;
  for(size_t index = 0; index != extent.size(); ++index)
  {
    DimensionSelection dimension;
    if(index < selection.size())
      dimension = selection[index];
    Size offset = 0, block = 1, count = 1, stride = 1;
    switch(dimension.kind)
    {
      case DimensionSelection::Kind::Slab:
        offset = dimension.offset;
        block = dimension.block;
        count = dimension.count;
        stride = dimension.stride;
        break;
      case DimensionSelection::Kind::Slice:
      {
        Size stop = dimension.stop;
        if(!dimension.has_stop)
        {
          if(extent[index] == unknown())
            throw std::runtime_error("Unknown stop of the slice " + what);
          stop = extent[index];
        }
        Size length = stop > dimension.start ?
            (stop - dimension.start + dimension.step - 1) / dimension.step : 0;
        offset = dimension.start;
        if(dimension.step == 1)
          block = length;
        else
        {
          count = length;
          stride = dimension.step;
        }
        break;
      }
      default:
        if(extent[index] == unknown())
          throw std::runtime_error("Unknown selection length " + what);
        block = extent[index];
    }
    slab.offset.push_back(offset);
    slab.block.push_back(block);
    slab.count.push_back(count);
    slab.stride.push_back(stride);
  }
  return slab;
}

//!
//! lengths of a selection, unknown() for unknown lengths
//!
hdf5::Dimensions selection_lengths(const Selection &selection,
                                   const hdf5::Dimensions &extent)
{
  hdf5::Dimensions lengths;
  for(size_t index = 0; index != extent.size(); ++index)
  {
    DimensionSelection dimension;
    if(index < selection.size())
      dimension = selection[index];
    switch(dimension.kind)
    {
      case DimensionSelection::Kind::Slab:
        lengths.push_back(dimension.block * dimension.count);
        break;
      case DimensionSelection::Kind::Slice:
      {
        Size stop = dimension.has_stop ? dimension.stop : extent[index];
        if(stop == unknown())
          lengths.push_back(unknown());
        else
          lengths.push_back(stop > dimension.start ?
              (stop - dimension.start + dimension.step - 1) / dimension.step
              : 0);
        break;
      }
      default:
        lengths.push_back(extent[index]);
    }
  }
  return lengths;
}

//!
//! shape of the block of a map in the virtual dataset
//!
hdf5::Dimensions block_shape(const MapDescription &map,
                             const hdf5::Dimensions &shape,
                             size_t position)
{
  size_t rank = shape.size();
  std::stringstream what;
  what << "of the map " << position << " (" << map.filename << ":"
       << map.fieldpath << ")";

  if(known(map.shape) && map.shape.size() <= rank)
    return expand(map.shape, rank);

  if(map.has_selection)
  {
    hdf5::Dimensions extent = shape;
    if(map.shape.size() == rank)
      for(size_t index = 0; index != rank; ++index)
        if(extent[index] == unknown())
          extent[index] = map.shape[index];
    hdf5::Dimensions lengths = selection_lengths(map.selection, extent);
    if(known(lengths))
      return lengths;
  }

  if(known(map.source_shape) || map.has_source_selection)
  {
    hdf5::Dimensions lengths = map.has_source_selection ?
        selection_lengths(map.source_selection,
                          map.source_shape.size() ==
                          map.source_selection.size() ?
                          map.source_shape :
                          hdf5::Dimensions(map.source_selection.size(),
                                           unknown())) :
        map.source_shape;
    if(known(lengths) && lengths.size() <= rank)
      return expand(lengths, rank);
  }

  // one entry along the first dimension, as the NeXus Data Writer does
  hdf5::Dimensions lengths(shape);
  if(!lengths.empty())
    lengths.front() = 1;
  if(!known(lengths))
    throw std::runtime_error("Cannot determine the shape " + what.str());
  return lengths;
}

//!
//! hyperslab of a map in the virtual dataset
//!
//! Maps without selections are stacked along the first dimension.
//!
Slab layout_slab(const MapDescription &map, const hdf5::Dimensions &shape,
                 const hdf5::Dimensions &block, Size &counter,
                 size_t position)
{
  std::stringstream what;
  what << "of the map " << position << " (" << map.filename << ":"
       << map.fieldpath << ")";

  if(map.has_selection)
  {
    // unknown lengths of the virtual dataset are given by the block; a
    // slice without stop then ends after the block, as it does in
    // selection_lengths() once the shape is known
    hdf5::Dimensions extent = shape;
    for(size_t index = 0; index != extent.size(); ++index)
      if(extent[index] == unknown())
      {
        extent[index] = block[index];
        if(index < map.selection.size() &&
           map.selection[index].kind == DimensionSelection::Kind::Slice &&
           !map.selection[index].has_stop && block[index] != 0)
          extent[index] = map.selection[index].start +
                          (block[index] - 1) * map.selection[index].step + 1;
      }
    Slab slab = make_slab(map.selection, extent, what.str());
    if(!slab.offset.empty())
      counter = std::max(counter, slab.end(0));
    return slab;
  }

  Slab slab;
  slab.offset = hdf5::Dimensions(block.size(), 0);
  slab.offset.front() = counter;
  slab.block = block;
  slab.count = hdf5::Dimensions(block.size(), 1);
  slab.stride = hdf5::Dimensions(block.size(), 1);
  counter += block.front();
  return slab;
}

size_t vds_rank(const hdf5::Dimensions &shape,
                const std::vector<MapDescription> &maps)
{
  if(!shape.empty())
    return shape.size();
  for(const auto &map: maps)
  {
    if(!map.shape.empty())
      return map.shape.size();
    if(map.has_selection)
      return map.selection.size();
  }
  for(const auto &map: maps)
    if(!map.source_shape.empty())
      return map.source_shape.size();
  throw std::runtime_error("Cannot determine the rank of the virtual dataset");
}

} // anonymous namespace


VirtualFieldBuilder::VirtualFieldBuilder(const Node &xml_node):
    ObjectBuilder(xml_node),
    datatype_builder_(xml_node)
{}

bool VirtualFieldBuilder::is_static() const
{
  const std::string &data =
      static_cast<const boost::property_tree::ptree &>(node()).data();
  if(data.find("$datasources.") != std::string::npos ||
     data.find("$var.") != std::string::npos)
    return false;

  bool has_map = false;
  for(const auto &child: node())
  {
    if(child.first == "datasource")
      return false;
    if(child.first == "map")
    {
      if(contains_datasource(child.second))
        return false;
      has_map = true;
    }
  }
  return has_map;
}

hdf5::Dimensions VirtualFieldBuilder::shape() const
{
  std::vector<MapDescription> maps = read_maps(node());
  hdf5::Dimensions shape = read_dimensions(node());
  if(shape.empty())
    shape = hdf5::Dimensions(vds_rank(shape, maps), unknown());
  if(known(shape))
    return shape;

  hdf5::Dimensions extent(shape.size(), 0);
  Size counter = 0;
  for(size_t position = 0; position != maps.size(); ++position)
  {
    hdf5::Dimensions block = block_shape(maps[position], shape, position);
    Slab slab = layout_slab(maps[position], shape, block, counter, position);
    for(size_t index = 0; index != shape.size(); ++index)
      extent[index] = std::max(extent[index], slab.end(index));
  }
  for(size_t index = 0; index != shape.size(); ++index)
    if(shape[index] == unknown())
      shape[index] = extent[index];
  return shape;
}

void VirtualFieldBuilder::build(const hdf5::node::Node &parent) const
{
  if(!is_static())
  {
    bool has_map = false;
    for(const auto &child: node())
      if(child.first == "map")
        has_map = true;
    SkippedObjectsCollector::add(
        "vds", parent, node(),
        has_map ? "maps provided by datasources" : "vds without maps");
    return;
  }

  std::string field_name = node().name();
  hdf5::node::Group parent_group;
  try
  {
    parent_group = dynamic_cast<const hdf5::node::Group &>(parent);
  }
  catch(const std::bad_cast&)
  {
    std::stringstream ss;
    ss << "The '" << parent.link().path() << "' node is not of the Group type";
    throw std::runtime_error(ss.str());
  }
  if(parent_group.nodes.exists(field_name))
  {
    std::stringstream ss;
    ss << "The '" << field_name << "' field at '" << parent.link().path()
       << "' already exists";
    throw std::runtime_error(ss.str());
  }

#if H5_VERSION_GE(1,10,0)
  std::vector<MapDescription> maps = read_maps(node());
  hdf5::Dimensions vshape = shape();
  hdf5::dataspace::Simple space(vshape, vshape);
  hdf5::datatype::Datatype datatype = datatype_builder_.build();

  hdf5::property::VirtualDataMaps vds_maps;
  Size counter = 0;
  for(size_t position = 0; position != maps.size(); ++position)
  {
    const MapDescription &map = maps[position];
    std::stringstream what;
    what << "of the map " << position << " (" << map.filename << ":"
         << map.fieldpath << ")";

    hdf5::Dimensions block = block_shape(map, vshape, position);
    Slab layout = layout_slab(map, vshape, block, counter, position);
    for(size_t index = 0; index != vshape.size(); ++index)
      if(layout.end(index) > vshape[index])
      {
        std::stringstream ss;
        ss << "The selection " << what.str()
           << " exceeds the shape of the virtual dataset '" << field_name
           << "'";
        throw std::runtime_error(ss.str());
      }
    hdf5::dataspace::View target_view(hdf5::dataspace::Simple(vshape),
                                      layout.hyperslab());

    // without a source shape the source has the block lengths; a source
    // selection with a lower rank attribute selects the trailing
    // dimensions of the block (its leading lengths are 1)
    hdf5::Dimensions source_extent = known(map.source_shape) ?
        map.source_shape : block;
    if(!known(map.source_shape) && map.has_source_selection &&
       map.source_rank != 0 && map.source_rank < source_extent.size())
      source_extent = hdf5::Dimensions(
          source_extent.end() - map.source_rank, source_extent.end());
    Size source_elements = 1;
    for(auto length: source_extent)
      source_elements *= length;
    hdf5::dataspace::View source_view;
    if(map.has_source_selection)
    {
      if(source_extent.size() < map.source_selection.size())
        source_extent = expand(source_extent, map.source_selection.size());
      Slab source = make_slab(map.source_selection, source_extent,
                              "of the source " + what.str());
      if(!known(map.source_shape))
        for(size_t index = 0; index != source_extent.size(); ++index)
          source_extent[index] = std::max(source_extent[index],
                                          source.end(index));
      source_elements = source.elements();
      source_view = hdf5::dataspace::View(
          hdf5::dataspace::Simple(source_extent), source.hyperslab());
    }
    else
      source_view = hdf5::dataspace::View(
          hdf5::dataspace::Simple(source_extent));

    if(source_elements != layout.elements())
    {
      std::stringstream ss;
      ss << "The source selection " << what.str() << " has "
         << source_elements << " elements but its block in the virtual "
         << "dataset '" << field_name << "' has " << layout.elements();
      throw std::runtime_error(ss.str());
    }
    vds_maps.push_back(hdf5::property::VirtualDataMap(
        target_view, map.filename, hdf5::Path(map.fieldpath), source_view));
  }

  hdf5::node::VirtualDataset dataset(parent_group, hdf5::Path(field_name),
                                     datatype, space, vds_maps);

  const auto &attributes = node().get_child("<xmlattr>");
  for(const boost::property_tree::ptree::value_type &v: attributes)
  {
    auto name = v.first.data();
    if(strcmp(name, "name") == 0)
      continue;
    write_tag_attribute(dataset, name, node().attribute(name).str_data());
  }

  // nested attribute tags
  ObjectBuilder builder(node());
  builder.build(dataset);
#else
  throw std::runtime_error("Virtual datasets require HDF5 1.10 or newer");
#endif
}

} // namespace xml
} // namespace nexus
} // namespace pni
