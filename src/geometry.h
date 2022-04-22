#ifndef R_TREE_GEOMETRY_H
#define R_TREE_GEOMETRY_H

#include <cstdlib>
#include <array>
#include <cassert>

namespace geometry
{
  /**
 * Bounds data of type T of N dimensions.
 *
 * Bounding box defined by two arrays l and h of length N,
 * which represent N pairs of lower and upper bound of in each of N dimensions of the box.
 * @tparam T box type
 */
  template<typename T>
  class box
  {
  public:

    /**
     * Builds a bounding box from vector of elements that contains them
     * @param points
     */
    box(const std::vector<T> &elements = std::vector<T>()) : empty(true), area(0)
    {
      bool first = true;
      for (const auto &p: elements)
      {
        for (size_t i = 0; i < T::size(); i++)
        {
          if (first)
          {
            l[i] = p[i];
            h[i] = p[i];
            first = false;
            empty = false;
          }
          else if (l[i] < p[i])
            l[i] = p[i];
          else
            h[i] = p[i];
        }
      }
      area = calculate_area();
    }

    /**
     * Builds a bounding box from a list of N constraints that represent bounds in each dimension.
     * @param list
     */
    box(const T &low, const T &high) : l(low), h(high), area(calculate_area())
    {
      assert(!(l <= h));
    }

    /**
     * Checks if this box overlaps with a given one.
     * @param b
     * @return true if the sum of areas covered by each box isn't the same as area covered by their union.
     */
    bool overlaps(const box &b) const
    {
      return get_area() + b.get_area() != area_covered_by_union(b);
    }

    /**
     * Checks if a given element is inside of this box.
     * @param x representing the given element
     * @return true if l < x < h where l and h represent lower and upper bounds of the box
     */
    bool contains(const T &x) const
    {
      return l <= x && x <= h;
    }

    /**
     * @return area
     */
    double get_area() const
    {
      return area;
    }

    /**
     * Calculates area covered by the union of the two boxes.
     *
     * Difference between sum of independent areas and their union is area covered by the overlap.
     * @param b other box in the union besides this
     * @return area
     */
    double area_covered_by_union(const box &b) const
    {
      double ret = get_area() + b.get_area();
      double subtract = 1;

      for (size_t i = 0; i < T::size(); i++)
      {
        double diff = (h[i] - l[i]) + (b.h[i] - b.l[i]) - (std::max(h[i], b.h[i]) - std::min(l[i], b.l[i]));
        subtract *= diff;
      }
      return ret - subtract;
    }

  private:
    T l, h;
    bool empty;
    double area;
    double calculate_area() const
    {
      if (empty)
        return 0;
      double a = 1;
      for (size_t i = 0; i < T::size(); i++)
        a *= (h[i] - l[i]);
      return a;
    }
  };

  /**
   * Template class for bounding
   * @tparam T
   * @tparam N
   */
  class point
  {
  public:

    point(size_t size) : N(size) {}

    point(std::vector<int> &&data) : coord(move(data)), N(data.size()) {}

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
    double get_distance(const point & p) const{
        double distance = 0;
        //euclidian distance will be used
        for(size_t i = 0; i < N; i++)
            distance += abs((*this)[i] - p[i]);
        return sqrt(distance);
    }

    static size_t size() { return N; }
  private:
    std::vector<int> coord;
    const size_t N;
  };
}
#endif //R_TREE_GEOMETRY_H
