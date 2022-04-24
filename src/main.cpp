#include "r_tree.h"
#include "sequential.h"

#include <iostream>
#include <iomanip>
#include "box.h"

using namespace std;
using namespace rtree;
using namespace geometry;

int main() {
    {
        srand(1);
        Rtree tree(2, 100);

        for(int i = 0; i < 34; i++){
            cout << i << endl;
            int first, second;
            first = rand() % 1000 - 500;
            second = rand() % 1000 - 500;
            if(i == 33 || i == 32)
                cout << "bad" << endl;

            tree.insert({{first, second}});
            cout << "adding {" << first << "," << second << "}" << endl;
            std::vector<geometry::point> output = tree.search({{-500, -500},
                                                               {500,  500}});



            output = tree.search({{-500, -500},
                                                               {500,  500}});
            for (auto const &x: output)
                cout << x << "," << endl;
            cout << "--------------------" << endl;
        }


        std::vector<geometry::point> output = tree.search({{-500, -500},
                                                           {500,  500}});
        for (auto const &x: output)
            cout << x << "," << endl;

    }

}
