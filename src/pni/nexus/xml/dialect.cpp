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

#include <pni/nexus/xml/dialect.hpp>
#include <h5cpp/contrib/nexus/ebool.hpp>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <map>
#include <sstream>
#include <vector>

namespace pni {
namespace nexus {
namespace xml {

namespace {

thread_local Dialect current_dialect = Dialect::PNINEXUS;

enum class AttributeType { Int64, Int32, Bool, FloatVector };

//! known attributes of the NeXus Data Writer with their types
const std::map<std::string, AttributeType> &typed_attributes()
{
  static const std::map<std::string, AttributeType> types = {
    {"signal", AttributeType::Int64},
    {"axis", AttributeType::Int64},
    {"primary", AttributeType::Int32},
    {"offset", AttributeType::Int64},
    {"stride", AttributeType::Int64},
    {"restricts", AttributeType::Int64},
    {"minOccus", AttributeType::Int64},
    {"maxOccus", AttributeType::Int64},
    {"ignoreExtraGroups", AttributeType::Bool},
    {"ignoreExtraFields", AttributeType::Bool},
    {"ignoreExtraAttributes", AttributeType::Bool},
    {"vector", AttributeType::FloatVector}};
  return types;
}

std::string trim(const std::string &value)
{
  size_t start = value.find_first_not_of(" \t\r\n");
  if(start == std::string::npos)
    return std::string();
  size_t stop = value.find_last_not_of(" \t\r\n");
  return value.substr(start, stop - start + 1);
}

bool to_integer(const std::string &value, int64_t &result)
{
  std::string text = trim(value);
  if(text.empty())
    return false;
  try
  {
    size_t position = 0;
    long long number = std::stoll(text, &position);
    if(position != text.size())
      return false;
    result = static_cast<int64_t>(number);
    return true;
  }
  catch(...)
  {
    return false;
  }
}

bool to_bool(const std::string &value, bool &result)
{
  std::string text = trim(value);
  std::transform(text.begin(), text.end(), text.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  if(text == "true" || text == "1")
    result = true;
  else if(text == "false" || text == "0")
    result = false;
  else
    return false;
  return true;
}

bool to_floats(const std::string &value, std::vector<double> &result)
{
  std::string text = value;
  for(auto &c: text)
    if(c == ',' || c == '[' || c == ']')
      c = ' ';
  std::stringstream stream(text);
  std::string item;
  result.clear();
  while(stream >> item)
  {
    try
    {
      size_t position = 0;
      double number = std::stod(item, &position);
      if(position != item.size())
        return false;
      result.push_back(number);
    }
    catch(...)
    {
      return false;
    }
  }
  return !result.empty();
}

void write_string_attribute(const hdf5::node::Node &object,
                            const std::string &name,
                            const std::string &value)
{
  auto utf8_type = hdf5::datatype::create<std::string>();
  utf8_type.encoding(hdf5::datatype::CharacterEncoding::UTF8);
  object.attributes.create(name, utf8_type, hdf5::dataspace::Scalar())
    .write(value);
}

} // anonymous namespace

DialectScope::DialectScope(Dialect dialect):
    previous_(current_dialect)
{
  current_dialect = dialect;
}

DialectScope::~DialectScope()
{
  current_dialect = previous_;
}

Dialect DialectScope::current()
{
  return current_dialect;
}

void write_tag_attribute(const hdf5::node::Node &object,
                         const std::string &name,
                         const std::string &value)
{
  if(current_dialect == Dialect::NEXDATAS)
  {
    auto known = typed_attributes().find(name);
    if(known != typed_attributes().end())
    {
      switch(known->second)
      {
        case AttributeType::Int64:
        {
          int64_t number;
          if(to_integer(value, number))
          {
            object.attributes.create(name, hdf5::datatype::create<int64_t>(),
                                     hdf5::dataspace::Scalar()).write(number);
            return;
          }
          break;
        }
        case AttributeType::Int32:
        {
          int64_t number;
          if(to_integer(value, number) && number >= INT32_MIN &&
             number <= INT32_MAX)
          {
            int32_t number32 = static_cast<int32_t>(number);
            object.attributes.create(name, hdf5::datatype::create<int32_t>(),
                                     hdf5::dataspace::Scalar()).write(number32);
            return;
          }
          break;
        }
        case AttributeType::Bool:
        {
          bool flag;
          if(to_bool(value, flag))
          {
            hdf5::datatype::EBool ebool = flag ? hdf5::datatype::EBool::True
                                               : hdf5::datatype::EBool::False;
            object.attributes.create(
                name, hdf5::datatype::create<hdf5::datatype::EBool>(),
                hdf5::dataspace::Scalar()).write(ebool);
            return;
          }
          break;
        }
        case AttributeType::FloatVector:
        {
          std::vector<double> numbers;
          if(to_floats(value, numbers))
          {
            object.attributes.create(
                name, hdf5::datatype::create<double>(),
                hdf5::dataspace::Simple({numbers.size()})).write(numbers);
            return;
          }
          break;
        }
      }
    }
  }
  write_string_attribute(object, name, value);
}

} // namespace xml
} // namespace nexus
} // namespace pni
