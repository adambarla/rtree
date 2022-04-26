#ifndef R_TREE_GEOMETRY_H
#define R_TREE_GEOMETRY_H

#include <cstdlib>
#include <fstream>
#include <ostream>
#include <array>
#include <cassert>
#include <utility>
#include <vector>
#include "point.h"

namespace geometry
{
  /**
 * Bounds data of type T of N dimensions.
 *
 * Bounding box defined by two arrays l and h of length N,
 * which represent N pairs of lower and upper bound of in each of N dimensions of the box.
 * @tparam T box type
 */
  class box
  {
  public:

    /**
     * Builds a bounding box from vector of elements that contains them
     * @param points
     */
    box(const std::vector<point> &elements = std::vector<point>());


    /**
     * Builds a bounding box from a lower and upper bound
     * @param p
     */
    box(const point &p);


    /**
     * Builds a bounding box from a list of N constraints that represent bounds in each dimension.
     * @param list
     */
    box(point low, point high);


    /**
     * Checks if this box overlaps with a given one.
     * @param b
     * @return true if the sum of areas covered by each box isn't the same as area covered by their union.
     */
    bool overlaps(const box &b) const;


    /**
     * Checks if a given element is inside of this box.
     * @param x representing the given element
     * @return true if l < x < h where l and h represent lower and upper bounds of the box
     */
    bool contains(const point &x) const;

    /**
     * @return area
     */
    double get_area() const;


    /**
     * Calculates area covered by the union of the two boxes.
     *
     * Difference between sum of independent areas and their union is area covered by the overlap.
     * @param b other box in the union besides this
     * @return area
     */
    double area_covered_by_union(const box &b) const;

    double area_covered_by_expansion(const box &b) const;

    void load(std::fstream &s, size_t dimension);

    void save(std::fstream &s) const;

    void expand(const geometry::box& newBox);

    static size_t size_in_file(size_t dimension);

  private:
    point l, h;
    bool empty;
    double area;
    double calculate_area() const;
  };
}

#endif //R_TREE_GEOMETRY_H
