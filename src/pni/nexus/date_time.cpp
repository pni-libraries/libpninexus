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
// Created on: Dec 7, 2017
//

#include <pni/nexus/date_time.hpp>
#include <cstdio>
#include <boost/date_time/local_time_adjustor.hpp>
#include <boost/date_time/c_local_time_adjustor.hpp>

namespace pni {
namespace nexus {

namespace {

//!
//! offset to UTC as +HHMM or -HHMM
//!
std::string format_offset(const boost::posix_time::time_duration &delta)
{
  long minutes = static_cast<long>(delta.total_seconds() / 60);
  char sign = minutes < 0 ? '-' : '+';
  if(minutes < 0)
    minutes = -minutes;

  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "%c%02ld%02ld",
                sign, minutes / 60, minutes % 60);
  return std::string(buffer);
}

//!
//! local date-time string of a UTC time with the offset at that time
//!
std::string local_date_time_str(const boost::posix_time::ptime &utc_time)
{
  using namespace boost::posix_time;
  typedef boost::date_time::c_local_adjustor<ptime> local_adj;

  ptime local_time = local_adj::utc_to_local(utc_time);
  return to_iso_extended_string(local_time) +
         format_offset(local_time - utc_time);
}

} // anonymous namespace

//---------------------------------------------------------------------
std::string DateTime::__get_utc_delta()
{
  using namespace boost::posix_time;

  typedef boost::date_time::c_local_adjustor<ptime> local_adj;
  //get utc time
  ptime utc_time    = microsec_clock::universal_time();
  //convert universal time to local time
  ptime system_time = local_adj::utc_to_local(utc_time);
  //difference between universal time and local time
  return format_offset(system_time - utc_time);
}

//---------------------------------------------------------------------
std::string DateTime::__get_date_time_str(const boost::posix_time::ptime &t)
{
  //t is a local time
  std::string dtime = to_iso_extended_string(t);
  std::string utc_delta = __get_utc_delta();
  return dtime+utc_delta;
}

//---------------------------------------------------------------------
std::string DateTime::get_date_time_str()
{
  using namespace boost::posix_time;
  return local_date_time_str(microsec_clock::universal_time());
}

//---------------------------------------------------------------------
std::string DateTime::get_date_time_str(const time_t &t)
{
  using namespace boost::posix_time;
  //time_t is a UTC time
  return local_date_time_str(from_time_t(t));
}

} // namespace nexus
} // namespace pni
