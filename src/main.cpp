#include "r_tree.h"

#include <iostream>
#include <iomanip>

using namespace rtree;

int main()
{
  Rtree<geometry::point<int,2>,50> t;
  geometry::box<geometry::point<int,2>> b((std::vector<geometry::point<int,2>>()));
  t.insert({2,3});
  std::cout << std::setw(5);
}
