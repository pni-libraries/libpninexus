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
// Authors:
//         Jan Kotanski <jan.kotanski@desy.de>
// Created on: Dec 1, 2026
//
#include <boost/test/unit_test.hpp>
#include <pni/nexus/date_time.hpp>
#include <cstdlib>
#include <stdlib.h>
#include <ctime>
#include <string>

using namespace pni;

namespace {

//! sets the TZ environment variable, an empty value removes it
void set_tz(const char *value)
{
#ifdef _WIN32
  _putenv_s("TZ", value);
  _tzset();
#else
  if(*value)
    setenv("TZ", value, 1);
  else
    unsetenv("TZ");
  tzset();
#endif
}

//! returns the TZ environment variable
bool get_tz(std::string &value)
{
#ifdef _WIN32
  char *buffer = nullptr;
  size_t size = 0;
  if(_dupenv_s(&buffer, &size, "TZ") != 0 || buffer == nullptr)
    return false;
  value = buffer;
  free(buffer);
  return true;
#else
  const char *buffer = std::getenv("TZ");
  if(buffer == nullptr)
    return false;
  value = buffer;
  return true;
#endif
}

//! sets the time zone for the lifetime of the object
class TimeZone
{
  public:
    TimeZone(const std::string &tz)
    {
      has_old_ = get_tz(old_);
      set_tz(tz.c_str());
    }

    ~TimeZone()
    {
      set_tz(has_old_ ? old_.c_str() : "");
    }

  private:
    bool has_old_ = false;
    std::string old_;
};

} // anonymous namespace

BOOST_AUTO_TEST_SUITE(DateTimeTest)

BOOST_AUTO_TEST_CASE(test_utc)
{
  TimeZone tz("UTC0");
  BOOST_CHECK_EQUAL(nexus::DateTime::get_date_time_str(time_t(0)),
                    "1970-01-01T00:00:00+0000");
}

BOOST_AUTO_TEST_CASE(test_offset_with_minutes)
{
  // time_t is UTC: 00:00 UTC is 05:30 local time
  TimeZone tz("XST-5:30");
  BOOST_CHECK_EQUAL(nexus::DateTime::get_date_time_str(time_t(0)),
                    "1970-01-01T05:30:00+0530");
}

BOOST_AUTO_TEST_CASE(test_negative_offset)
{
  TimeZone tz("YST3:30");
  BOOST_CHECK_EQUAL(nexus::DateTime::get_date_time_str(time_t(86400)),
                    "1970-01-01T20:30:00-0330");
}

BOOST_AUTO_TEST_CASE(test_now)
{
  TimeZone tz("XST-5:30");
  std::string now = nexus::DateTime::get_date_time_str();
  BOOST_CHECK(now.size() > 5);
  BOOST_CHECK_EQUAL(now.substr(now.size() - 5), "+0530");
}

BOOST_AUTO_TEST_SUITE_END()
