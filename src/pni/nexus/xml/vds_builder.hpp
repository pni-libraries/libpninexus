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
#pragma once

#include <pni/nexus/xml/object_builder.hpp>
#include <pni/nexus/xml/datatype_builder.hpp>
#include <pni/windows.hpp>
#include <h5cpp/hdf5.hpp>

namespace pni {
namespace nexus {
namespace xml {

//!
//! @ingroup nexus_xml_classes
//! @brief builder for virtual datasets
//!
//! Builds a virtual dataset from a `vds` tag as used by the NeXus Data
//! Writer, e.g.
//!
//! @code
//! <vds name="data" type="NX_INT32" units="counts">
//!   <dimensions rank="2">
//!     <dim index="1" value="10"/><dim index="2" value="5"/>
//!   </dimensions>
//!   <map target="scan_00001.h5://entry/data">
//!     <dimensions rank="2">
//!       <dim index="1" value="5"/><dim index="2" value="5"/>
//!     </dimensions>
//!     <selection rank="2">
//!       <slab index="1" offset="0" block="5" count="1" stride="1"/>
//!     </selection>
//!     <sourceview>
//!       <dimensions rank="2">...</dimensions>
//!       <selection rank="2">...</selection>
//!     </sourceview>
//!   </map>
//!   <map filename="scan_00002.h5" fieldpath="/entry/data"/>
//! </vds>
//! @endcode
//!
//! Every `map` describes a block of the virtual dataset. Its source is
//! given by `target`, i.e. `file://path`, `file::/path`, `h5file:/...` or
//! `/path` in the same file, or by `filename` and `fieldpath` with
//! `/data` as the default path.
//!
//! The `selection` of a map, with `slab` (offset, block, count, stride)
//! or `slice` (start, stop, step) tags, gives the position of the block
//! in the virtual dataset. Maps without a selection are stacked along the
//! first dimension. The `dimensions` of a map give the shape of its block.
//! A `sourceview` selects a part of the source dataset, the whole source
//! is used otherwise. Indices of `dim`, `slab` and `slice` tags are
//! 1-based as in the NeXus Data Writer.
//!
//! The shape of the virtual dataset is taken from its `dimensions`.
//! Lengths which are missing or are not numbers are computed from the
//! extent of the maps.
//!
//! Maps filled during the scan, i.e. maps with datasources, cannot be
//! built from the XML only. A `vds` with such a map is skipped as
//! a whole.
//!
class PNINEXUS_EXPORT VirtualFieldBuilder : public ObjectBuilder
{
  private:
    DatatypeBuilder datatype_builder_;

  public:
    VirtualFieldBuilder() = default;
    VirtualFieldBuilder(const VirtualFieldBuilder &) = default;
    VirtualFieldBuilder(const Node &xml_node);

    //!
    //! @brief true if all maps can be built from the XML
    //!
    //! Maps with datasources, e.g. `$datasources.name` or `datasource`
    //! tags, are filled during the scan.
    //!
    bool is_static() const;

    //!
    //! @brief shape of the virtual dataset
    //!
    //! Lengths which are not given by the dimensions of the vds tag are
    //! computed from the extent of the maps.
    //!
    //! @throws std::runtime_error if the shape cannot be determined
    //!
    hdf5::Dimensions shape() const;

    //!
    //! @brief creates the virtual dataset below parent
    //!
    //! Nothing is created if the vds is not static.
    //!
    //! @throws std::runtime_error if the vds cannot be created
    //!
    virtual void build(const hdf5::node::Node &parent) const;
};

} // namespace xml
} // namespace nexus
} // namespace pni
