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
#include <boost/test/unit_test.hpp>
#include <pni/nexus.hpp>

using namespace hdf5;
using namespace pni;

struct SearchTestFixture
{
    file::File nexus_file;
    node::Group root_group;
    node::Group entry;
    SearchTestFixture()
    {
      nexus_file = nexus::create_file("SearchTest.nxs",file::AccessFlags::Truncate);
      root_group = nexus_file.root();

      entry = nexus::BaseClassFactory::create(root_group,"entry_01","NXentry");

      node::Group instrument = nexus::BaseClassFactory::create(entry,"instrument","NXinstrument");
      nexus::BaseClassFactory::create(instrument,"detector_1","NXdetector");
      nexus::BaseClassFactory::create(instrument,"detector_2","NXdetector");

      nexus::BaseClassFactory::create(root_group,"entry_02","NXentry");
      nexus::BaseClassFactory::create(root_group,"entry_03","NXentry");
    }
};

BOOST_FIXTURE_TEST_SUITE(SearchTest,SearchTestFixture)

BOOST_AUTO_TEST_CASE(test_get_entries)
{
  nexus::GroupList entries = nexus::search(root_group,nexus::IsEntry());
  BOOST_CHECK(entries.size() == 3);
  BOOST_CHECK(entries[0].link().path().name() == "entry_01");
  BOOST_CHECK(entries[1].link().path().name() == "entry_02");
  BOOST_CHECK(entries[2].link().path().name() == "entry_03");
}

BOOST_AUTO_TEST_CASE(test_get_detectors_recursive)
{
  nexus::GroupList detectors = nexus::search(entry,nexus::IsDetector(),true);
  BOOST_CHECK(detectors.size() == 2);
  BOOST_CHECK(detectors[0].link().path().name() == "detector_1");
  BOOST_CHECK(detectors[1].link().path().name() == "detector_2");
}

BOOST_AUTO_TEST_CASE(test_search_with_link_cycle)
{
  // a soft link to a parent group and a dangling link
  node::Group instrument = entry.nodes["instrument"];
  node::link(entry, instrument, hdf5::Path("loop"));
  node::link(hdf5::Path("/does/not/exist"), instrument, hdf5::Path("dangling"));

  nexus::GroupList detectors = nexus::search(entry,nexus::IsDetector(),true);
  BOOST_CHECK(detectors.size() == 2);
  nexus::GroupList entries = nexus::search(root_group,nexus::IsEntry(),true);
  // entry_01 is also found once by the soft link /entry_01/instrument/loop
  BOOST_CHECK(entries.size() == 4);
}

BOOST_AUTO_TEST_CASE(test_visit_links)
{
  std::vector<std::string> names;
  nexus::visit_links(entry, [&](const node::Link &link)
                     { names.push_back(link.path().name()); });
  std::vector<std::string> expected = {"instrument","detector_1","detector_2"};
  BOOST_CHECK(names == expected);
}

BOOST_AUTO_TEST_SUITE_END()
