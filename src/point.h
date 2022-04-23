//
// Created by koledjoz on 23.4.2022.
//

#ifndef BI_VWM_POINT_H
#define BI_VWM_POINT_H
#include <cstdlib>
#include <fstream>
#include <ostream>
#include <array>
#include <cassert>
#include <utility>
#include <vector>
#include "box.h"




namespace geometry{

    class box;

    class point
    {
    public:

        point(size_t size = 0) : N(size) {}

        point(std::initializer_list<int> list) : N(list.size())
        {
            auto l_it = list.begin();
            auto c_it = coord.begin();
            for (size_t i = 0; i < N; ++i)
                *(c_it++) = *(l_it++);
        }

        const int &operator[](size_t i) const { return coord[i]; }

        int &operator[](size_t i) { return coord[i]; }

        bool operator<=(const point &p) const
        {
            assert(N == p.size());
            for (size_t i = 0; i < N; i++)
                if (coord[i] <= p.coord[i])
                    return false;
            return true;
        }

        size_t size() const { return N; }
        double get_distance(const point &p) const
        {
            double distance = 0;
            //euclidian distance will be used
            for (size_t i = 0; i < N; i++)
                distance += abs((*this)[i] - p[i]);
            return sqrt(distance);
        }

        void load(std::fstream &s)
        {
            s.read((char *) (&N), sizeof(N));
            coord.clear();
            int tmp;
            for (size_t j = 0; j < N; ++j)
            {
                s.read((char *) (&tmp), sizeof(tmp));
                coord.push_back(tmp);
            }
        }

        void save(std::fstream &s) const
        {
            s.write((char *) (&N), sizeof(N));
            s.write((char *) (coord.data()), sizeof(int));
        }

        size_t size_in_file() const
        {
            return sizeof(N) + N * sizeof(int);
        }

        void print_self(std::ostream & out) const {
            out << "{";
            for(int i = 0; i < N; i++){
                if(i==0)
                    out << coord[i];
                else
                    out << "," << coord[i];
            }
            out << "}";
        }

        geometry::box get_box();

    private:
        std::vector<int> coord;
        size_t N;




    };



}


#endif //BI_VWM_POINT_H
