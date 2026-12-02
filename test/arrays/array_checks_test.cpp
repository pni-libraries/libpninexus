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
#ifdef __GNUG__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
#include <boost/test/unit_test.hpp>
#ifdef __GNUG__
#pragma GCC diagnostic pop
#endif

#include <pni/arrays.hpp>
#include <pni/arrays/index_iterator.hpp>
#include <vector>

using namespace pni;

namespace {

dynamic_array<float64> make_array(const shape_t &shape, float64 start)
{
  auto a = dynamic_array<float64>::create(shape);
  float64 value = start;
  for(auto &x: a)
    x = value++;
  return a;
}

} // anonymous namespace

BOOST_AUTO_TEST_SUITE(array_checks_test)

BOOST_AUTO_TEST_CASE(arithmetic_size_mismatch)
{
  auto a = make_array(shape_t{3}, 0);
  auto b = make_array(shape_t{5}, 0);
  BOOST_CHECK_THROW(a + b, size_mismatch_error);
  BOOST_CHECK_THROW(a - b, size_mismatch_error);
  BOOST_CHECK_THROW(a * b, size_mismatch_error);
  BOOST_CHECK_THROW(a / b, size_mismatch_error);

  // scalars match arrays of any size
  auto r = make_array(shape_t{3}, 0);
  BOOST_CHECK_NO_THROW(r = a + 2.0);
  BOOST_CHECK_NO_THROW(r = 2.0 * a);
  BOOST_CHECK_EQUAL(r[2], 4.0);
}

BOOST_AUTO_TEST_CASE(chained_expression)
{
  // the temporary a+b is kept by the expression
  auto a = make_array(shape_t{4}, 1);
  auto b = make_array(shape_t{4}, 10);
  auto c = make_array(shape_t{4}, 100);
  const auto expression = a + b + c;
  const auto d = a * b - c;
  std::vector<float64> padding(1000, -1.0); // reuses freed stack memory
  (void)padding;
  for(size_t i = 0; i != 4; ++i)
  {
    BOOST_CHECK_EQUAL(expression[i], a[i] + b[i] + c[i]);
    BOOST_CHECK_EQUAL(d[i], a[i] * b[i] - c[i]);
  }
}

BOOST_AUTO_TEST_CASE(converting_assignment)
{
  auto a = make_array(shape_t{2, 3}, 0);
  auto f = dynamic_array<float32>::create(shape_t{2});
  BOOST_CHECK_THROW(f = a, size_mismatch_error);

  auto g = dynamic_array<float32>::create(shape_t{3, 2});
  BOOST_CHECK_NO_THROW(g = a);
  BOOST_CHECK_EQUAL(g[5], 5.0f);
}

BOOST_AUTO_TEST_CASE(equality_with_shapes)
{
  auto a = make_array(shape_t{2, 3}, 0);
  auto b = make_array(shape_t{3, 2}, 0);
  auto c = make_array(shape_t{2, 3}, 0);
  auto d = make_array(shape_t{2}, 0);
  BOOST_CHECK(!(a == b));
  BOOST_CHECK(a != b);
  BOOST_CHECK(a == c);
  BOOST_CHECK(!(a == d));
  BOOST_CHECK(!(d == a));
}

BOOST_AUTO_TEST_CASE(view_bounds)
{
  auto a = make_array(shape_t{3}, 0);
  BOOST_CHECK_THROW(a(slice(0, 10)), index_error);
  BOOST_CHECK_NO_THROW(a(slice(0, 3)));

  auto m = make_array(shape_t{2, 3}, 0);
  BOOST_CHECK_THROW(m(slice(0, 2), slice(1, 4)), index_error);
  BOOST_CHECK_THROW(m(std::vector<slice>{slice(0, 3), slice(0, 3)}),
                    index_error);
  const auto &cm = m;
  BOOST_CHECK_THROW(cm(slice(0, 3), 0), index_error);
  auto v = m(1, slice(0, 3));
  BOOST_CHECK_EQUAL(v[2], 5.0);
}

BOOST_AUTO_TEST_CASE(slice_values)
{
  BOOST_CHECK_THROW(slice(0, 5, 0), range_error);
  slice s{3};
  BOOST_CHECK_EQUAL(s.first(), 3u);
  BOOST_CHECK_EQUAL(s.last(), 4u);
  BOOST_CHECK_EQUAL(s.stride(), 1u);
  BOOST_CHECK(s == slice(3));
  BOOST_CHECK_THROW((slice{0, 5, 0}), range_error);
  BOOST_CHECK_THROW((slice{0, 5, 1, 2}), range_error);
}

BOOST_AUTO_TEST_CASE(scalar_const_access)
{
  const scalar<float64> s(3.5);
  BOOST_CHECK_EQUAL(*s.begin(), 3.5);
  const float64 &ref = s[0];
  BOOST_CHECK_EQUAL(ref, 3.5);
  auto iter = s.begin();
  BOOST_CHECK_EQUAL(*iter, 3.5);
}

BOOST_AUTO_TEST_CASE(index_iterator_state)
{
  typedef index_iterator<shape_t, dynamic_cindex_map> iterator_type;
  iterator_type iter(shape_t{2, 3}, 4);
  BOOST_CHECK((*iter == shape_t{1, 1}));
  ++iter;
  BOOST_CHECK((*iter == shape_t{1, 2}));
  iterator_type begin(shape_t{2, 3}, 0);
  BOOST_CHECK((*begin == shape_t{0, 0}));
}

BOOST_AUTO_TEST_CASE(large_index_map)
{
  // sizes above 2^31 elements are not truncated
  auto map = map_utils<dynamic_cindex_map>::create(shape_t{65536, 65536});
  BOOST_CHECK_EQUAL(map.max_elements(), size_t(65536) * size_t(65536));
  BOOST_CHECK_EQUAL(map.offset(shape_t{65535, 65535}),
                    size_t(65536) * size_t(65536) - 1);
  auto index = map.template index<shape_t>(size_t(65536) * size_t(65535));
  BOOST_CHECK((index == shape_t{65535, 0}));
}

BOOST_AUTO_TEST_SUITE_END()
