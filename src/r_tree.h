#ifndef R_TREE_R_TREE_H
#define R_TREE_R_TREE_H

#include <cstdlib>
#include <cmath>
#include <experimental/filesystem>

// reference https://dl.acm.org/doi/epdf/10.1145/971697.602266

namespace rtree
{
  /**
   * Bounds data of type T of N dimensions.
   *
   * Bounding box defined by two arrays l and h of length N,
   * which represent N pairs of lower and upper bound of in each of N dimensions of the box.
   * @tparam T data type representing a dimension of the box
   * @tparam N number of dimensions
   */
  template<typename T,
          const size_t N>
  class box
  {
  public:
    /**
     * Builds a bounding box from vector of N dimensional points
     * @param points
     */
    box(const std::vector<std::array<T, N>> &points);

    /**
     * Builds a bounding box from a list of N constraints that represent bounds in each dimension.
     * @param list
     */
    box(const std::pair<T, T>(&list)[N]);

    /**
     * Checks if this box overlaps with a given one.
     * @param b
     * @return true if the sum of areas covered by each box isn't the same as area covered by their union.
     */
    bool overlaps(const box &b) const;

    /**
     * Checks if a given point is inside of this box.
     * @param entry representing the given point
     * @return true if the point fits bounds in all N dimensions
     */
    bool contains(const std::array<T, N> &entry) const;

    /**
     * Calculates the "area" covered by the box in N dimensions.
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

    /**
     * Calculates the area that needs to be added to the box, so it covers the entry.
     *
     * If the return value is 0 the entry is already contained in the box.
     * @param entry
     * @return area
     */
    double area_covered_by_expansion(const std::array<T, N> &entry) const;

  private:
    std::array<T, N> l, h;
  };

  template<typename T, const size_t N>
  box<T, N>::box(const std::vector<std::array<T, N>> &points)
  {
    bool first = true;
    for (const auto &p: points)
      for (size_t i = 0; i < N; i++)
      {
        if (first)
        {
          l[i] = p[i];
          h[i] = p[i];
          first = false;
        }
        else if (l[i] < p[i])
          l[i] = p[i];
        else
          h[i] = p[i];
      }
  }

  template<typename T, const size_t N>
  box<T, N>::box(const std::pair<T, T>(&list)[N])
  {
    for (size_t i = 0; i < N; i++)
    {
      l[i] = list[i].first;
      h[i] = list[i].second;
    }
  }

  template<typename T, const size_t N>
  bool box<T, N>::contains(const std::array<T, N> &entry) const
  {
    for (int i = 0; i < N; i++)
    {
      if (entry[i] < this->l[i] || entry[i] > this->h[i])
        return false;
    }
    return true;
  }

  template<typename T, const size_t N>
  double box<T, N>::get_area() const
  {
    double area = 1;
    for (int i = 0; i < N; i++)
    {
      area *= (this->h[i] - this->l[i]);
    }
    return area;
  }

  template<typename T, const size_t N>
  double box<T, N>::area_covered_by_union(const box &b) const
  {
    double ret = this->getArea() + b.getArea();
    double subtract = 1;

    for (int i = 0; i < N; i++)
    {
      double diff = (this->h[i] - this->l[i]) + (b.h[i] - b.l[i]) - (max(this->h[i], b.h[i]) - min(this->l[i], b.l[i]));
      subtract *= diff;
    }
    return ret - subtract;
  }

  template<typename T, const size_t N>
  bool box<T, N>::overlaps(const box &b) const
  {
    return this->getArea() + b.getArea() != areaCovered(b);
  }

  template<typename T, const size_t N>
  double box<T, N>::area_covered_by_expansion(const std::array<T, N> &entry) const
  {
    // TODO implement calculation of the expanded area (see definition)
    return 0;
  }



  template<typename T, const size_t N>
  class node
  {
  public:

    /**
     * Function  recursively searches all child nodes which have a bonding box that overlaps with a given search area.
     * @param result vector containing entries that were found in the search area
     * @param S bonding box defining area to be searched
     */
    virtual void search_recursive(std::vector<std::array<T, N>> &result, const box<T, N> &S) const;

    /**
     * Function finds the best suiting node from the children.
     * @param entry data to be inserted
     * @return shared pointer to the leaf node to which the data can be inserted
     */
    virtual std::shared_ptr<node> choose_leaf(const std::array<T, N> &entry) const;

    // TODO add split_node
    // TODO add find_leaf (or reuse choose leaf)

  protected:
    box<T, N> bounds;
  private:
    std::vector<std::shared_ptr<node>> children;
  };

  template<typename T, const size_t N>
  void node<T, N>::search_recursive(std::vector<std::array<T, N>> &result, const box<T, N> &S) const
  {
    if (this->bounds.overlaps(S))
      for (const auto &child: this->children)
        child->search_recursive(result, S);
  }

  template<typename T, const size_t N>
  std::shared_ptr<node<T, N>> node<T, N>::choose_leaf(const std::array<T, N> &entry) const
  {
    double min = INFINITY;
    std::shared_ptr<node> best = nullptr;
    // choosing node with the bounding box that will expand the least after insertion
    for (const auto &child: children)
    {
      double val = child->bounds.area_covered_by_expansion(entry);
      if (val < min)
      {
        min = val;
        best = child;
      }
    }
    return best->choose_leaf(entry);
  }

  template<typename T, const size_t N>
  class leaf : public node<T,N>
  {
  public:

    /**
     * Function finds entries that belong to the search area and adds them to result.
     * @param result vector containing entries that were found in the search area
     * @param S bonding box defining area to be searched
     */
    void search_recursive(std::vector<std::array<T, N>> &result, const box<T, N> &S) const override;

    /**
     * Returns itself because it's a leaf node.
     * @param entry
     * @return shared pointer to itself
     */
    std::shared_ptr<node<T,N>> choose_leaf(const std::array<T, N> &entry) const override;

  private:
    std::vector<std::array<T, N>> entries;
  };

  template<typename T, const size_t N>
  void leaf<T, N>::search_recursive(std::vector<std::array<T, N>> &result, const box<T, N> &S) const
  {
    if (this->bounds.overlaps(S))
      for (auto const &entry: entries)
        if (S.hasInside(entry))
          result.push_back(entry);
  }

  template<typename T, const size_t N>
  std::shared_ptr<node<T, N>> leaf<T, N>::choose_leaf(const std::array<T, N> &entry) const
  {
    return this;
  }

  namespace split_algorithms
  {
    /**
     * Function that splits a node in quadratic time.
     *
     * Values from the given node are placed to new node or they stay where they were.
     * @tparam T data type
     * @tparam N dimension count
     * @param node node to split
     * @return new node that was created by splitting the given node.
     */
    template<typename T, const size_t N>
    std::shared_ptr<node<T, N>> quadratic_split(std::shared_ptr<node<T,N>> node)
    {
      // TODO implement quadratic split based on the reference paper
    }

    /**
     * Function that splits a node in linear time.
     *
     * Values from the given node are placed to new node or they stay where they were.
     * @tparam T data type
     * @tparam N dimension count
     * @param node node to split
     * @return new node that was created by splitting the given node.
     */
    template<typename T, const size_t N>
    std::shared_ptr<node<T,N>> linear_split(std::shared_ptr<node<T,N>> node)
    {
      // TODO implement linear split based on the reference paper
    }
  }

  /**
   *
   * @tparam T type of data in the r-tree
   * @tparam N number of dimensions of the bounding box
   * @tparam M maximum number of entries that fit to one node
   * @tparam m minimum number of entries in a node (default is M/2)
   * @tparam F function for node splitting (default is linear splitting)
   */
  template<typename T,
          const size_t N,
          const size_t M,
          const size_t m = M / 2,
          std::shared_ptr<node<T,N>> (*F)(int) = split_algorithms::linear_split>
  class Rtree
  {
  public:
    /**
     *
     * @param path optional specification of the location where the r-tree index will be saved, base case is ./
     */
    explicit Rtree(std::experimental::filesystem::path path = "./");

    /**
     * Find all index records whose bounding boxes overlap a search rectangle S
     *
     * Function starts a search on root node,,
     * which recursively searches all child nodes which have a bonding box that overlaps with a given search area.
     * If any of the nodes is a leaf, function finds entries that belong to the search area and returns them.
     *
     * @param S bonding box defining area to be searched
     * @return vector of all entries in the search area
     */
    std::vector<std::array<T, N>> search(const box<T, N> &S) const;

    /**
     * Inserting a new entry.
     *
     * The new entry is inserted to one of the leaf nodes. If the node overflows, it's be split
     * and the split propagates to parent nodes. If the root node is split, the tree grows.
     *
     * @see rtree::Rtree::node::choose_leaf
     * @see rtree::Rtree::leaf::choose_leaf
     */
    void insert(const std::array<T, N> &entry);

    // TODO add deletion


  private:

    static_assert(m <= M / 2,
                  "Minimum number of elements in an r-tree should be no more than half of the maximum number of "
                  "elements.");
    std::experimental::filesystem::path dest;
    std::shared_ptr<node<T,N>> root;
  };

  template<typename T, const size_t N, const size_t M, const size_t m, std::shared_ptr<node<T, N>> (*F)(int)>
  Rtree<T, N, M, m, F>::Rtree(std::experimental::filesystem::path path)
          : dest(std::move(path)), root(new leaf<T,N>)
  {
  }

  template<typename T, const size_t N, const size_t M, const size_t m, std::shared_ptr<node<T, N>> (*F)(int)>
  std::vector<std::array<T, N>> Rtree<T, N, M, m, F>::search(const box<T, N> &S) const
  {
    std::vector<std::array<T, N>> result;
    root->search_recursive(result, S);
    return result;
  }

  template<typename T, const size_t N, const size_t M, const size_t m, std::shared_ptr<node<T, N>> (*F)(int)>
  void Rtree<T, N, M, m, F>::insert(const std::array<T, N> &entry)
  {
    std::shared_ptr<node<T,N>> node = choose_leaf(entry);
    if (node.can_insert())
      node.insert(entry);
    else
    {

    }
    // TODO insert to leaf (or merge choosing and inserting in methods of nodes and leaf)
    // TODO if the insert causes root to split create new root node
  }
}

#endif //R_TREE_R_TREE_H
