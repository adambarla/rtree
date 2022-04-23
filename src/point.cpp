//
// Created by koledjoz on 23.4.2022.
//
#include "point.h"
#include "box.h"

geometry::point::point(size_t size) : N(size) {}

geometry::point::point(std::initializer_list<int> list) : N(list.size())
{
auto l_it = list.begin();
auto c_it = coord.begin();
for (size_t i = 0; i < N; ++i)
*(c_it++) = *(l_it++);
}

const int &geometry::point::operator[](size_t i) const { return coord[i]; }

int &geometry::point::operator[](size_t i) { return coord[i]; }

bool geometry::point::operator<=(const point &p) const
{
    assert(N == p.size());
    for (size_t i = 0; i < N; i++)
        if (coord[i] <= p.coord[i])
            return false;
    return true;
}

size_t geometry::point::size() const { return N; }


double geometry::point::get_distance(const point &p) const
{
    double distance = 0;
    //euclidian distance will be used
    for (size_t i = 0; i < N; i++)
        distance += abs((*this)[i] - p[i]);
    return std::sqrt(distance);
}

void geometry::point::load(std::fstream &s)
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

void geometry::point::save(std::fstream &s) const
{
    s.write((char *) (&N), sizeof(N));
    s.write((char *) (coord.data()), sizeof(int));
}

size_t geometry::point::size_in_file() const
{
    return sizeof(N) + N * sizeof(int);
}

void geometry::point::print_self(std::ostream & out) const {
    out << "{";
    for(int i = 0; i < N; i++){
        if(i==0)
            out << coord[i];
        else
            out << "," << coord[i];
    }
    out << "}";
}


geometry::box geometry::point::get_box() {
    return geometry::box(*this);
}

geometry::box geometry::point::area_by_distance(double distance) const{
    int x = ceil(distance);
    geometry::point low(*this);
    geometry::point high(*this);
    for(int i = 0; i < coord.size(); i++){
        low.coord[i] -= x;
        high.coord[i] += x;
    }
    return geometry::box(low, high);
}

std::ostream& operator<<(std::ostream& os, const geometry::point& pt)
{
    pt.print_self(os);
    return os;
}



