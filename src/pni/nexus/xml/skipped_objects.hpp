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

#include <h5cpp/hdf5.hpp>
#include <pni/nexus/xml/node.hpp>
#include <pni/windows.hpp>
#include <string>
#include <vector>

namespace pni {
namespace nexus {
namespace xml {

//!
//! @ingroup nexus_xml_classes
//! @brief an XML element which was not built
//!
//! Elements whose content is provided by datasources of the NeXus Data
//! Writer, e.g. links with target datasources or virtual datasets with
//! maps filled during the scan, cannot be built from the XML only.
//!
struct SkippedObject
{
  //! tag of the element, e.g. `link` or `vds`
  std::string tag;
  //! HDF5 path of the object which was not created
  std::string path;
  //! reason why the object was not created
  std::string reason;
  //! the XML element
  std::string xml;
};

using SkippedObjects = std::vector<SkippedObject>;

//!
//! @ingroup nexus_xml_classes
//! @brief collects skipped XML elements while it exists
//!
//! Builders report skipped elements with add(). They are appended to the
//! list of the innermost collector of the current thread. Without
//! a collector they are not recorded.
//!
//! @code
//! SkippedObjects skipped;
//! {
//!   SkippedObjectsCollector collector(skipped);
//!   builder.build(root);
//! }
//! @endcode
//!
class PNINEXUS_EXPORT SkippedObjectsCollector
{
  private:
    SkippedObjects *objects_;
    SkippedObjectsCollector *previous_;

  public:
    explicit SkippedObjectsCollector(SkippedObjects &objects);
    ~SkippedObjectsCollector();
    SkippedObjectsCollector(const SkippedObjectsCollector &) = delete;
    SkippedObjectsCollector &operator=(const SkippedObjectsCollector &) = delete;

    //!
    //! @brief reports a skipped element
    //!
    //! @param tag tag of the element
    //! @param parent the parent object of the element
    //! @param element the XML element
    //! @param reason the reason why the element was skipped
    //!
    static void add(const std::string &tag, const hdf5::node::Node &parent,
                    const Node &element, const std::string &reason);
};

} // namespace xml
} // namespace nexus
} // namespace pni
