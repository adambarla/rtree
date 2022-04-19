#ifndef R_TREE_R_TREE_H
#define R_TREE_R_TREE_H

#include <cstdlib>
#include <math.h>
#include<experimental/filesystem>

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
    box(const std::vector<std::array<T, N>> &points);
    box(const std::pair<T, T>(&list)[N]);
    bool overlaps(const box &b);
      bool hasInside(const std::array<T,N>& entry);
      double getArea();
      double area_covered(const box &b);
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
    bool box<T, N>::hasInside(const std::array<T,N>& entry){
        for(int i = 0; i < N; i++){
            if(entry[i] < this->l[i] || entry[i] > this->h[i])
                return false;
        }
        return true;
    }

    template<typename T, const size_t N>
    double box<T, N>::getArea(){
        double area = 1;
        for(int i = 0; i < N; i ++){
            area *= (this->h[i] - this->l[i]);
        }
        return area;
    }

    template<typename T, const size_t N>
    double box<T, N>::area_covered(const box &b)
    {
        double ret = this->getArea() + b.getArea();
        double subtract = 1;

        for(int i = 0; i < N; i++){
            double diff = (this->h[i] - this->l[i]) + (b.h[i] - b.l[i]) - (max(this->h[i],b.h[i]) - min(this->l[i], b.l[i]));
            subtract *= diff;
        }
        return ret - subtract;

    }

  template<typename T, const size_t N>
  bool box<T, N>::overlaps(const box &b)
  {
      return this->getArea() + b.getArea() != areaCovered(b);
  }

  /**
   *
   * @tparam T type of data in the r-tree
   * @tparam F object with functor inside to split nodes
   * @tparam N number of dimensions of the bounding box
   * @tparam M maximum number of entries that fit to one node
   * @tparam m minimum number of entries in a node
   */
  template<typename T,
          typename F,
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
     * Function starts a search on root node,,
     * which recursively searches all child nodes which have a bonding box that overlaps with a given search area.
     * If any of the nodes is a leaf, function finds entries that belong to the search area and returns them.
     *
     * @param S bonding box defining area to be searched
     * @return vector of all entries in the search area
     */
    std::vector<std::array<T, N>> search(const box<T, N> & S) const;

    /**
     * Inserting a new entry.
     *
     * The new entry is inserted to one of the leaf nodes. If the node overflows, it's be split
     * and the split propagates to parent nodes. If the root node is split, the tree grows.
     *
     * @see rtree::Rtree::node::choose_leaf
     * @see rtree::Rtree::leaf::choose_leaf
     */
    void insert(const std::array<T,N> & entry);

    // TODO add deletion


  private:
    class node
    {
    public:
      /**
       * Function  recursively searches all child nodes which have a bonding box that overlaps with a given search area.
       * @param result vector containing entries that were found in the search area
       * @param S bonding box defining area to be searched
       */
      virtual void search_recursive(std::vector<std::array<T, N>> &result, const box<T, N> &S) const
      {
          if(this->bounds.overlaps(S)){
              for(const auto & child : this->children){
                  child->search_recursive(result, S);
              }
          }
          return;
      }
      /**
       * Function finds the best suiting node from the children. // TODO add template parameter function for choosing
       * strategy
       * @param entry data to be inserted
       * @return shared pointer to the leaf node to which the data can be inserted
       */
      virtual std::shared_ptr<node> choose_leaf(const std::array<T,N> & entry) const
      {
          // TODO implement algorithm for finding the best amongst the children
          double min = INFINITY;
          std::shared_ptr<node> best = nullptr;
          //prejdem vsetkych synov a posudim, kto je najlepsi, porovnavam nejake ich skore a hladam minimalne
          for(const auto & child : this->children){
              double val = F(child.data(), entry);
              if(val < min){
                  min = val;
                  best = child;
              }
          }
        // TODO recursively search the best child node
        return best->choose_leaf(entry);
      }

      
      // TODO add split_node
      // TODO add find_leaf (or reuse choose leaf)

    protected:
      box<T,N> bounds;
    private:
      std::vector<std::shared_ptr<node>> children;
    };

    class leaf : public node
    {
    public:



      /**
       * Function finds entries that belong to the search area and adds them to result.
       * @param result vector containing entries that were found in the search area
       * @param S bonding box defining area to be searched
       */
      void search_recursive(std::vector<std::array<T, N>> &result, const box<T, N> &S) const override
      {
          if(this->bounds.overlaps(S)){
              for(auto const & entry : entries){
                  if(S.hasInside(entry)){
                      result.push_back(entry);
                  }
              }
          }
          return;
      }
      /**
       * Returns itself because it's a leaf node.
       * @param entry
       * @return shared pointer to itself
       */
      std::shared_ptr<node> choose_leaf(const std::array<T,N> & entry) const override
      {
        return this;
      }

    private:
      std::vector<std::array<T,N>> entries;
    };

    static_assert(m <= M / 2,
                  "Minimum number of elements in an r-tree should be no more than half of the maximum number of "
                  "elements.");
    std::experimental::filesystem::path dest;
    std::shared_ptr<node> root;


  };


  template<typename T, typename F, const size_t N, const size_t M, const size_t m>
  Rtree<T, F, N, M, m>::Rtree(std::experimental::filesystem::path path)
  : dest(std::move(path)), root(new leaf)
  {
  }
    template<typename T, typename F, const size_t N, const size_t M, const size_t m>
  std::vector<std::array<T, N>> Rtree<T, F, N, M, m>::search(const box<T, N> & S) const
  {
    std::vector<std::array<T, N>> result;
    root->search_recursive(result,S);
    return result;
  }
    template<typename T, typename F, const size_t N, const size_t M, const size_t m>
  void Rtree<T, F, N, M, m>::insert(const std::array<T, N> &entry)
  {
    std::shared_ptr<node> leaf = choose_leaf(entry);
    // TODO insert to leaf (or merge choosing and inserting in methods of nodes and leaf)
    // TODO if the insert causes root to split create new root node
  }
}

#endif //R_TREE_R_TREE_H
