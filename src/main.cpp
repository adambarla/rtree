#include "r_tree.h"
#include "sequential.h"

#include <iostream>
#include <iomanip>
#include "box.h"

using namespace std;
using namespace rtree;
using namespace geometry;

int main()
{
  /*database newData(2);

  newData.insert(geometry::point({1, 0}));
  newData.insert(geometry::point({2, 2}));
  newData.insert(geometry::point({3, 3}));
  newData.insert(geometry::point({4, 6}));
  newData.insert(geometry::point({6, 0}));
  newData.insert(geometry::point({8, -15}));
  newData.insert(geometry::point({8, 12}));
  newData.insert(geometry::point({115, 51}));
  newData.insert(geometry::point({-5, 15}));

  std::vector<geometry::point> output = newData.searchRange(geometry::box(geometry::point({0, 0}), geometry::point({5, 5})));

  for(auto const & x : )*/

  Rtree tree(2, 100);
  tree.insert({{45,45},{45,45},{45,45},{45,45},{45,45},{45,45},{45,45},{45,45},{45,45},{45,45},{45,45},{45,45},{45,
                                                                                                                45}});
//  tree.insert({{1,5},{-8,5},{0,9},{158,165},{-15,46},{0,0},{9,2}});
//  cout <<tree.find_nearest({1,1}) << endl;
//  std::vector<geometry::point> output = tree.search({{-5,-5},{5,5}});
//  for(auto const & x : output)
//      cout << x << "," << endl;


}
