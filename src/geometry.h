#ifndef R_TREE_GEOMETRY_H
#define R_TREE_GEOMETRY_H

#include <cstdlib>
#include <fstream>
#include <ostream>
#include <array>
#include <cassert>
#include <utility>

namespace geometry
{
  /**
 * Template class for bounding
 * @tparam T
 * @tparam N
 */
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

  private:
    std::vector<int> coord;
    size_t N;




  };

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
    box(const std::vector<point> &elements = std::vector<point>()) : empty(true), area(0)
    {
      size_t size;
      bool first = true;
      for (const auto &p: elements)
      {
        for (size_t i = 0; i < p.size(); i++)
        {
          if (first)
          {
            l[i] = p[i];
            h[i] = p[i];
            size = p.size();
            first = false;
            empty = false;
          }
          else if (l[i] < p[i])
            l[i] = p[i];
          else
            h[i] = p[i];
          assert(p.size() == size);
        }
      }
      area = calculate_area();
    }

    /**
     * Builds a bounding box from a lower and upper bound
     * @param p
     */
    box(const point &p) : l(p), h(p), area(calculate_area())
    {
    }

    /**
     * Builds a bounding box from a list of N constraints that represent bounds in each dimension.
     * @param list
     */
    box(point low, point high) : l(std::move(low)), h(std::move(high)), area(calculate_area())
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
    bool contains(const point &x) const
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

      for (size_t i = 0; i < l.size(); i++)
      {
        double diff = (h[i] - l[i]) + (b.h[i] - b.l[i]) - (std::max(h[i], b.h[i]) - std::min(l[i], b.l[i]));
        subtract *= diff;
      }
      return ret - subtract;
    }

    double area_covered_by_expansion(const box &b) const
    {
      return area_covered_by_union(b) - area;
    }

    void load(std::fstream &s)
    {
      l.load(s);
      h.load(s);
      empty = false;
      area = get_area();
    }

    void save(std::fstream &s) const
    {
      l.save(s);
      h.save(s);
    }

    size_t size_in_file() const
    {
      return 2 * l.size_in_file();
    }

  private:
    point l, h;
    bool empty;
    double area;
    double calculate_area() const
    {
      if (empty)
        return 0;
      double a = 1;
      for (size_t i = 0; i < l.size(); i++)
        a *= (h[i] - l[i]);
      return a;
    }
  };
}

std::ostream& operator<<(std::ostream& os, const geometry::point& pt)
{
    pt.print_self(os);
    return os;
}



#endif //R_TREE_GEOMETRY_H
