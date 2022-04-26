#include "box.h"
#include "point.h"

geometry::box::box(const std::vector<point> &elements)
        : l(0), h(0), empty(true), area(0) {
    size_t size;
    bool first = true;
    for (const auto &p: elements) {
        for (size_t i = 0; i < p.size(); i++) {
            if (first) {
                l[i] = p[i];
                h[i] = p[i];
                size = p.size();
                first = false;
                empty = false;
            } else if (l[i] < p[i])
                l[i] = p[i];
            else
                h[i] = p[i];
            assert(p.size() == size);
        }
    }
    area = calculate_area();
}

geometry::box::box(const geometry::point &p)
        : l(p), h(p), empty(false), area(calculate_area()) {
    assert(l <= h);

}

geometry::box::box(geometry::point low, geometry::point high)
        : l(std::move(low)), h(std::move(high)), empty(false), area(calculate_area()) {
}

bool geometry::box::overlaps(const geometry::box &b) const {
    return b.contains(l) || b.contains(h)
    || contains(b.l) || contains(b.h)
    || get_area() + b.get_area() != area_covered_by_union(b);
}

bool geometry::box::contains(const geometry::point &x) const {
    return l <= x && x <= h;
}

double geometry::box::get_area() const {
    return area;
}

double geometry::box::area_covered_by_union(const geometry::box &b) const {
    if(this->empty)
        return b.area;
    double result = 1;
    for(int i = 0; i < l.size(); i++){
        result *= std::abs(std::max(h[i],b.h[i]) - std::min(l[i],b.l[i]));
    }
    return result;







    /*double ret = get_area() + b.get_area();
    double subtract = 1;

    for (size_t i = 0; i < l.size(); i++) {
        double diff = (h[i] - l[i]) + (b.h[i] - b.l[i]) - (std::max(h[i], b.h[i]) - std::min(l[i], b.l[i]));
        subtract *= diff;
    }
    return ret - subtract;*/
}

double geometry::box::area_covered_by_expansion(const geometry::box &b) const {
    return area_covered_by_union(b) - area;
}

void geometry::box::load(std::fstream &s, size_t dimension) {
    l.load(s, dimension);
    h.load(s, dimension);
    empty = false;
    area = get_area();
}

void geometry::box::save(std::fstream &s) const {
    l.save(s);
    h.save(s);
}

double geometry::box::calculate_area() const {
    if (empty)
        return 0;
    double a = 1;
    for (size_t i = 0; i < l.size(); i++)
        a *= (h[i] - l[i]);
    return a;
}


void geometry::box::expand(const geometry::box &newBox) {
    if(this->empty){
        l = geometry::point(newBox.l);
        h = geometry::point(newBox.h);
        empty = false;
    }
    else {
        for (size_t i = 0; i < l.size(); i++)
            l[i] = std::min(l[i], newBox.l[i]);
        for (size_t i = 0; i < h.size(); i++)
            h[i] = std::max(h[i], newBox.h[i]);
    }
    area = calculate_area();
}

size_t geometry::box::size_in_file(size_t dimenstion) {
    return 2 * geometry::point::size_in_file(dimenstion);
}