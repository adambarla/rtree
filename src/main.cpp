#include "r_tree.h"

#include <iostream>
#include <iomanip>

using namespace std;
using namespace rtree;
using namespace geometry;

int main()
{
  Rtree t(2,4096);
  box b;
  point<int,2> p{2,3};
  t.insert({{2,3},{1,2},p});
  std::cout << std::setw(5);
}
