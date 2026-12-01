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

#include <pni/nexus/xml/skipped_objects.hpp>
#include <pni/nexus/xml/node.hpp>
#include <boost/property_tree/xml_parser.hpp>
#include <sstream>

namespace pni {
namespace nexus {
namespace xml {

namespace {

thread_local SkippedObjectsCollector *current_collector = nullptr;
thread_local SkippedObjects *current_objects = nullptr;

//!
//! the element as XML without the XML declaration
//!
std::string element_xml(const std::string &tag, const Node &element)
{
  boost::property_tree::ptree document;
  document.add_child(tag, element);
  std::stringstream stream;
  boost::property_tree::write_xml(stream, document);
  std::string xml = stream.str();
  if(xml.compare(0, 5, "<?xml") == 0)
  {
    size_t end = xml.find("?>");
    if(end != std::string::npos)
      xml = xml.substr(end + 2);
  }
  size_t start = xml.find_first_not_of(" \t\r\n");
  size_t stop = xml.find_last_not_of(" \t\r\n");
  if(start == std::string::npos)
    return std::string();
  return xml.substr(start, stop - start + 1);
}

} // anonymous namespace

SkippedObjectsCollector::SkippedObjectsCollector(SkippedObjects &objects):
    objects_(&objects),
    previous_(current_collector)
{
  current_collector = this;
  current_objects = objects_;
}

SkippedObjectsCollector::~SkippedObjectsCollector()
{
  current_collector = previous_;
  current_objects = previous_ ? previous_->objects_ : nullptr;
}

void SkippedObjectsCollector::add(const std::string &tag,
                                  const hdf5::node::Node &parent,
                                  const Node &element,
                                  const std::string &reason)
{
  if(current_objects == nullptr)
    return;

  SkippedObject object;
  object.tag = tag;
  std::string parent_path = static_cast<std::string>(parent.link().path());
  std::string name = element.name();
  if(parent_path.empty() || parent_path.back() != '/')
    parent_path += "/";
  object.path = parent_path + name;
  object.reason = reason;
  object.xml = element_xml(tag, element);
  current_objects->push_back(object);
}

} // namespace xml
} // namespace nexus
} // namespace pni
