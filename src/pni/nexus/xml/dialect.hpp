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
#include <pni/windows.hpp>
#include <string>

namespace pni {
namespace nexus {
namespace xml {

//!
//! @ingroup nexus_xml_classes
//! @brief XML dialect
//!
//! The dialects differ in the objects they create from the same XML:
//!
//! * PNINEXUS (default): the current behaviour of libpninexus.
//! * NEXDATAS: as the NeXus Data Writer, i.e. fields with
//!   `<strategy mode="STEP"/>` and a datasource get a growing dimension
//!   of length 0 (the first one or the one given by the `grows`
//!   attribute of the strategy) and all their dimensions are unlimited;
//!   known tag attributes such as `signal`, `axis` and `primary` are
//!   integers, `vector` is a float array; links with datasources are
//!   not created, also with a target attribute, as their targets are
//!   provided by the datasources.
//!
enum class Dialect
{
  PNINEXUS,
  NEXDATAS
};

//!
//! @ingroup nexus_xml_classes
//! @brief sets the XML dialect of the current thread while it exists
//!
//! Builders use the dialect of the innermost scope, PNINEXUS without
//! a scope.
//!
class PNINEXUS_EXPORT DialectScope
{
  private:
    Dialect previous_;

  public:
    explicit DialectScope(Dialect dialect);
    ~DialectScope();
    DialectScope(const DialectScope &) = delete;
    DialectScope &operator=(const DialectScope &) = delete;

    //!
    //! @brief the dialect of the current thread
    //!
    static Dialect current();
};

//!
//! @ingroup nexus_xml_classes
//! @brief writes an XML tag attribute as an HDF5 attribute
//!
//! Attributes are UTF-8 strings. In the NEXDATAS dialect the known
//! attributes of the NeXus Data Writer get its types: `signal`, `axis`,
//! `offset`, `stride`, `restricts`, `minOccus` and `maxOccus` are 64-bit
//! integers, `primary` is a 32-bit integer, `ignoreExtraGroups`,
//! `ignoreExtraFields` and `ignoreExtraAttributes` are booleans and
//! `vector` is an array of floats. Values which cannot be converted are
//! written as strings.
//!
//! @param object the object of the attribute
//! @param name the attribute name
//! @param value the attribute value
//!
PNINEXUS_EXPORT void write_tag_attribute(const hdf5::node::Node &object,
                                         const std::string &name,
                                         const std::string &value);

} // namespace xml
} // namespace nexus
} // namespace pni
