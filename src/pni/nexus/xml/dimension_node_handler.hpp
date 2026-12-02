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
#pragma once

#include <h5cpp/hdf5.hpp>
#include <pni/parsers.hpp>
#include <pni/nexus/xml/node.hpp>
#include <pni/windows.hpp>

namespace pni {
namespace nexus {
namespace xml {

using ParserType = pni::parser<hdf5::Dimensions::value_type>;

using IndexValue = std::pair<hdf5::Dimensions::value_type,
                             hdf5::Dimensions::value_type>;
using IndexValueVector = std::vector<IndexValue>;

bool operator<(const IndexValue &lhs,const IndexValue &rhs);

class PNINEXUS_EXPORT DimensionNodeHandler
{
  private:
    static IndexValue index_value_from_node(const Node &node,
                                            bool unknown_allowed = false);
  public:
    //!
    //! \brief dimension lengths of a dimensions node
    //!
    //! The lengths of dim nodes without values or with values which are not
    //! numbers, e.g. values provided by datasources of the NeXus Data
    //! Writer, are unknown if unknown_allowed is true. Unknown lengths are
    //! set to unknown_length(). Otherwise such dim nodes raise exceptions.
    //! A rank without dim nodes gives rank unknown lengths if
    //! unknown_allowed is true, otherwise an empty first dimension and
    //! lengths of 1, e.g. (0,1,1).
    //!
    static hdf5::Dimensions dimensions(const Node &node,
                                       bool unknown_allowed = false);

    //!
    //! \brief length of unknown dimensions
    //!
    static hdf5::Dimensions::value_type unknown_length();
};


} // namespace xml
} // namespace nexus
} // namespace pni
