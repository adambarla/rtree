#include "r_tree.h"
#include "sequential.h"

#include <iostream>
#include <iomanip>
#include "box.h"

using namespace std;
using namespace rtree;

int main()
{
    database newData(2);


    box newBox = box(point({2,2}));

    /*newData.insert(geometry::point({1,0}));
    newData.insert(geometry::point({2,2}));
    newData.insert(geometry::point({3,3}));
    newData.insert(geometry::point({4,6}));
    newData.insert(geometry::point({6,0}));
    newData.insert(geometry::point({8,-15}));
    newData.insert(geometry::point({8,12}));
    newData.insert(geometry::point({115,51}));
    newData.insert(geometry::point({-5,15}));



    std::vector<geometry::point> output = newData.searchRange(geometry::box(geometry::point({0,0}), geometry::point({5,5})));
    for(auto const & p : geometry::point){
        cout << p << endl;
    }*/

    /*
  Rtree t;
  box<point<int,2>> b;
  point<int,2> p{2,3};
  t.insert({{2,3},{1,2},p});
  std::cout << std::setw(5);*/
}
