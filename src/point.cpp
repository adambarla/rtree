#include "point.h"
#include "box.h"

geometry::point::point(size_t size) : N(size) {}

geometry::point::point(std::initializer_list<int> list) : N(list.size()) {
    coord = std::vector<int>(list.begin(), list.end());
}

geometry::point::point(std::vector<int> list) : coord(list.begin(), list.end()), N(list.size()) {
}

const int &geometry::point::operator[](size_t i) const { return coord[i]; }

int &geometry::point::operator[](size_t i) { return coord[i]; }

bool geometry::point::operator<=(const point &p) const {

    if (N != p.size())
        assert(false);
    for (size_t i = 0; i < N; i++)
        if (coord[i] > p.coord[i])
            return false;
    return true;
}

size_t geometry::point::size() const { return N; }

double geometry::point::get_distance(const point &p) const {
    double distance = 0;
    //euclidian distance will be used
    for (size_t i = 0; i < N; i++)
        distance += abs((*this)[i] - p[i]);
    return std::sqrt(distance);
}

void geometry::point::load(std::fstream &s, size_t dimension) {
    N = dimension;
    coord.clear();
    int tmp;
    for (size_t j = 0; j < N; ++j) {
        s.read(reinterpret_cast<char *> (&tmp), sizeof(tmp));
        coord.push_back(tmp);
    }
}

void geometry::point::save(std::fstream &s) const {
    s.write(reinterpret_cast<const char *> (coord.data()), coord.size() * sizeof(int));
}

void geometry::point::print_self(std::ostream &out) const {
    out << "{";
    for (size_t i = 0; i < N; i++) {
        if (i == 0)
            out << coord[i];
        else
            out << "," << coord[i];
    }
    out << "}";
}

geometry::box geometry::point::get_box() const {
    return {*this};
}

geometry::box geometry::point::area_by_distance(double distance) const {
    int x = ceil(distance);
    geometry::point low(*this);
    geometry::point high(*this);
    for (size_t i = 0; i < coord.size(); i++) {
        low.coord[i] -= x;
        high.coord[i] += x;
    }
    return {low, high};
}

size_t geometry::point::size_in_file(size_t dimenstion) {
    return dimenstion * sizeof(int);
}

std::ostream &operator<<(std::ostream &os, const geometry::point &pt) {
    pt.print_self(os);
    return os;
}



