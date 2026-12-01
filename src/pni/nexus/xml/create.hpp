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
// Created on: Dec 14, 2017
//
#pragma once

#include <h5cpp/core/filesystem.hpp>
#include <h5cpp/hdf5.hpp>
#include <pni/windows.hpp>
#include <pni/nexus/xml/skipped_objects.hpp>
#include <pni/nexus/xml/dialect.hpp>


namespace pni {
namespace nexus {
namespace xml {

//!
//! @brief create NeXus objects from an XML file
//!
//! Reads the content of an XML file and creates NeXus objects below a parent
//! object.
//!
//! @param parent reference to the parent object
//! @param xml_file reference to the path of the XML file
//!
PNINEXUS_EXPORT void create_from_file(const hdf5::node::Node &parent,const fs::path &xml_file);


//!
//! @brief create NeXus objects from XML data
//!
//! Reads XML data from a string and creates NeXus objects from it below a
//! parent object.
//!
//! @param parent reference to the parent object
//! @param xml_data reference to the data string
//!
PNINEXUS_EXPORT void create_from_string(const hdf5::node::Node &parent,const std::string &xml_data);

//!
//! @ingroup nexus_xml_classes
//! @brief create objects from an XML file and report skipped elements
//!
//! Elements which cannot be built from the XML only, e.g. links with
//! target datasources or virtual datasets with maps filled during the
//! scan, are returned.
//!
//! @param dialect the XML dialect, see Dialect
//! @return the skipped elements
//!
PNINEXUS_EXPORT SkippedObjects create_from_file_with_report(const hdf5::node::Node &parent,
                                                            const fs::path &xml_file,
                                                            Dialect dialect = Dialect::PNINEXUS);

//!
//! @ingroup nexus_xml_classes
//! @brief create objects from an XML string and report skipped elements
//!
//! Elements which cannot be built from the XML only, e.g. links with
//! target datasources or virtual datasets with maps filled during the
//! scan, are returned.
//!
//! @param dialect the XML dialect, see Dialect
//! @return the skipped elements
//!
PNINEXUS_EXPORT SkippedObjects create_from_string_with_report(const hdf5::node::Node &parent,
                                                              const std::string &xml_data,
                                                              Dialect dialect = Dialect::PNINEXUS);


} // namespace xml
} // namespace nexus
} // namespace pni
