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
// Created on: Dec 8, 2017
//

#include <pni/nexus/predicates.hpp>
#include <boost/regex.hpp>

namespace pni {
namespace nexus {

std::string get_nx_class(const hdf5::node::Node &node)
{
  if(!node.attributes.exists("NX_class")) return std::string();

  hdf5::attribute::Attribute attribute = node.attributes["NX_class"];
  if(attribute.datatype().get_class() != hdf5::datatype::Class::String ||
     attribute.dataspace().size() != 1)
    return std::string();

  std::string value;
  hdf5::datatype::String file_type = attribute.datatype();
  attribute.read(value, file_type);

  size_t end = value.find_last_not_of(std::string("\0 ", 2));
  value.erase(end == std::string::npos ? 0 : end + 1);
  return value;
}

NodePredicate::~NodePredicate()
{}

IsBaseClass::IsBaseClass(const std::string &name):
    class_name_(name)
{}

IsBaseClass::~IsBaseClass()
{}

bool IsBaseClass::operator()(const hdf5::node::Node &node) const
{
  if(!hdf5::node::is_group(node)) return false;

  if(!node.attributes.exists("NX_class")) return false;

  if(!class_name_.empty())
    return get_nx_class(node)==class_name_;

  return true;
}

IsTransformation::IsTransformation():
    IsBaseClass("NXtransformations")
{}

IsEntry::IsEntry():
    IsBaseClass("NXentry")
{}

IsSubentry::IsSubentry():
    IsBaseClass("NXsubentry")
{}

IsDetector::IsDetector():
    IsBaseClass("NXdetector")
{}

IsInstrument::IsInstrument():
    IsBaseClass("NXinstrument")
{}

IsSample::IsSample():
    IsBaseClass("NXsample")
{}

IsData::IsData():
    IsBaseClass("NXdata")
{}


IsValidNeXusName::IsValidNeXusName():
    name_regex_("^[a-zA-Z0-9_]([a-zA-Z0-9_.]*[a-zA-Z0-9_])?$")
{}

bool IsValidNeXusName::operator()(const std::string &name) const
{
  return boost::regex_match(name,name_regex_);
}




} // namespace nexus
} // namespace pni
