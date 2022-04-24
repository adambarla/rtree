#ifndef BI_VWM_POINT_H
#define BI_VWM_POINT_H
#include <cstdlib>
#include <fstream>
#include <ostream>
#include <array>
#include <cassert>
#include <utility>
#include <vector>
#include <cmath>




namespace geometry{

    class box;

    class point
    {
    public:

        point(size_t size);

        point(std::initializer_list<int> list);

        point(std::vector<int> list);

        const int &operator[](size_t i) const;

        int &operator[](size_t i);

        bool operator<=(const point &p) const;

        size_t size() const;


        double get_distance(const point &p) const;

        void load(std::fstream &s, size_t dimension);

        void save(std::fstream &s) const;

        void print_self(std::ostream & out) const;

        box get_box() const;

        box area_by_distance(double distance) const;

        static size_t size_in_file(size_t dimenstion);

    private:
        std::vector<int> coord;
        size_t N;
    };
}

std::ostream& operator<<(std::ostream& os, const geometry::point& pt);


#endif //BI_VWM_POINT_H
