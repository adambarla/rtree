#ifndef R_TREE_R_TREE_H
#define R_TREE_R_TREE_H

#include <cstdlib>
#include<experimental/filesystem>

namespace rtree
{
/**
 *
 *
 * @tparam N number of dimensions of the bounding box
 * @tparam M maximum number of entries that fit to one node
 * @tparam m minimum number of entries in a node
 */
  template<const size_t N, const size_t M, const size_t m = M/2>
  class Rtree
  {
  public:
    /**
     *
     * @param path optional specification of the location where the r-tree index will be saved, base case is ./
     */
    explicit Rtree(std::experimental::filesystem::path path = "./");

    /**
     *
     */
//    void search() const;

    /**
     *
     */
//    void insert();

  private:
    static_assert(m <= M / 2,
                  "Minimum number of elements in an r-tree should be no more than half of the maximum number of "
                  "elements.");
    std::experimental::filesystem::path dest;

    /**
     *
     */
//    void choose_leaf() const;

    /**
     *
     */
//    void split_node() const;
  };
  template<const size_t N, const size_t M, const size_t m>
  Rtree<N, M, m>::Rtree(std::experimental::filesystem::path path)
  {
  }
}

#endif //R_TREE_R_TREE_H
