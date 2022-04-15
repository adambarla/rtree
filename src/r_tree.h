#ifndef R_TREE_R_TREE_H
#define R_TREE_R_TREE_H

#include <cstdlib>
#include<experimental/filesystem>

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
    box(const std::vector<std::array<T,N>> & points);
    box(const T(&list)[N];
    bool overlaps(const box &b);
  private:
    std::array<T, N> l, h;
    /**
     *
     * @param b bounding box to compare va
     * @return
     */

  };
  template<typename T, const size_t N>
  box<T, N>::box(const std::vector<std::array<T, N>> & points)
  {
    bool first = true;
    for(const auto & p : points)
      for(size_t i = 0; i < N; i++){
        if(first){
          l[i] = p[i];
          h[i] = p[i];
          first = false;
        }
        else if(l[i] < p[i])
          l[i] = p[i];
        else
          h[i] = p[i];
      }
  }
  template<typename T, const size_t N>
  box<T, N>::box(const std::pair<T,T>(&list)[N])
  {
    for(size_t i = 0; i < N; i++)
    {
      l[i] = list[i].first;
      h[i] = list[i].second;
    }
  }

  /**
   *
   * @tparam T type of data in the r-tree
   * @tparam N number of dimensions of the bounding box
   * @tparam M maximum number of entries that fit to one node
   * @tparam m minimum number of entries in a node
   */
  template<typename T,
          const size_t N,
          const size_t M,
          const size_t m = M / 2>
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
     * 1. If T si not a leaf check each entry to determine if
     * @paragraph
     */
    void search() const;

    /**
     *
     */
    void insert();

  private:
    class node
    {
    public:

    private:
    };
    static_assert(m <= M / 2,
                  "Minimum number of elements in an r-tree should be no more than half of the maximum number of "
                  "elements.");
    std::experimental::filesystem::path dest;
    std::shared_ptr<node> root

    /**
     *
     */
    void choose_leaf() const;

    /**
     *
     */
    void split_node() const;

    /**
     *
     */
    void adjust_tree()
    {
    }
  };
}

#endif //R_TREE_R_TREE_H
