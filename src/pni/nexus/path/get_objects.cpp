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
// Created on: Dec 18, 2017
//
#include <pni/nexus/path/utils.hpp>
#include <pni/nexus/path/make_relative.hpp>
#include <pni/nexus/containers.hpp>
#include <pni/nexus/algorithms.hpp>
#include <functional>
#include <algorithm>

namespace pni {
namespace nexus {

bool is_resolvable(const hdf5::node::Link &link)
{
  try
  {
    *link;
    return true;
  }
  catch(...)
  {
    return false;
  }
}

class AbsolutePathMatcher
{
  public:
    AbsolutePathMatcher(const Path &path):
      path_(path)
    {}

    bool operator()(const hdf5::node::Link &link) const
    {
      Path path;
      if(!is_resolvable(link))
        path = get_path(link);
      else
        path = get_path(*link);

      bool result = match(path,path_);
      return result;
    }

  private:
    Path path_;
};

class RelativePathMatcher
{
  public:
    RelativePathMatcher(const Path &path,const Path &base_path):
      path_(path),
      base_path_(base_path)
    {}

    bool operator()(const hdf5::node::Link &link) const
    {
      Path path;
      if(!is_resolvable(link))
        path = get_path(link);
      else
        path = get_path(*link);

      path = make_relative(base_path_,path);
      return match(path,path_);
    }

  private:
    Path path_;
    Path base_path_;
};

PathObjectList get_objects(const hdf5::node::Group &base, const std::string &str)
{
  // the string constructor removes '.' elements
  return get_objects(base,Path(str));
}


PathObjectList get_objects(const hdf5::node::Group &base, const char *str)
{
  return get_objects(base,Path(std::string(str)));
}

namespace {

bool is_parent_element(const Path::Element &element)
{
  return element.first == ".." && element.second.empty();
}

//!
//! resolves '..' elements: an element followed by '..' is removed with it,
//! leading '..' elements of a relative path move the base to its parent
//! (the root group is its own parent)
//!
void resolve_parents(hdf5::node::Group &base, Path &path)
{
  Path::ElementList elements;
  bool absolute = is_absolute(path);
  for(const auto &element: path)
  {
    if(!is_parent_element(element))
      elements.push_back(element);
    else if(!elements.empty() && !is_parent_element(elements.back()) &&
            !is_root_element(elements.back()))
      elements.pop_back();
    else if(!absolute)
      elements.push_back(element);
  }

  while(!elements.empty() && is_parent_element(elements.front()))
  {
    if(!base.link().path().is_root())
      base = base.link().parent();
    elements.pop_front();
  }

  Path resolved(path.filename(), elements, path.attribute());
  path = resolved;
}

} // anonymous namespace


PathObjectList get_objects(const hdf5::node::Group &group, const Path &input_path)
{
  PathObjectList list;
  hdf5::node::Group base = group;
  Path path = input_path;
  resolve_parents(base, path);

  if(path.has_attribute())
  {
    //if we are looking for attributes we first have to identify the parent
    //objects.
    NodeList parent_list;

    if(path.size()==0)
    {
      parent_list.push_back(base);
    }
    else
    {
      Path parent_path(path);
      parent_path.attribute(std::string());
      parent_list = get_objects(base,parent_path);
    }

    //once we have identified the parents we can select those who have
    //an attribute of appropriate name
    for(auto node: parent_list)
    {
      if(node.attributes.exists(path.attribute()))
        list.push_back(node.attributes[path.attribute()]);
    }
  }
  else
  {
    if(path.size()==0)
    {
      // an empty path refers to the base group itself
      list.push_back(base);
      return list;
    }

    // visit_links() does not loop on cycles of links
    std::function<bool(const hdf5::node::Link &)> matcher;
    if(is_absolute(path))
      matcher = AbsolutePathMatcher(path);
    else
      matcher = RelativePathMatcher(path,get_path(base));
    visit_links(base, [&](const hdf5::node::Link &link)
                {
                  if(matcher(link))
                    list.push_back(link);
                });
  }

  return list;
}

} // namespace nexus
} // namespace pni
