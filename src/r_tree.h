#ifndef R_TREE_R_TREE_H
#define R_TREE_R_TREE_H

#include <cstdlib>
#include <cmath>
#include <vector>
#include <array>
#include <memory>
#include <experimental/filesystem>
#include <unordered_set>
#include "geometry.h"
#include "algorithm.h"

// reference https://dl.acm.org/doi/epdf/10.1145/971697.602266

namespace rtree
{
  /**
   *
   * @tparam T type of data in the r-tree
   * @tparam M maximum number of entries that fit to one node
   * @tparam m minimum number of entries in a node (default is M/2)
   * @tparam A class implementing a static function for node splitting
   */
  template<typename T,
          const size_t M,
          const size_t m = M / 2,
          class A = algorithm::linear>
  class Rtree
  {
  public:

    /**
     *
     * @param path optional specification of the location where the r-tree index will be saved, base case is ./
     */
    explicit Rtree(std::experimental::filesystem::path path = "./")
            : dest(std::move(path)), root(new leaf)
    {
    }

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
    std::vector<T> search(const geometry::box<T> &S) const
    {
      std::vector<T> result;
      root->search_recursive(result, S);
      return result;
    }

    /**
     * Inserting a new entries in an initilizer list.
     *
     * The new entry is inserted to one of the leaf nodes. If the node overflows, it's be split
     * and the split propagates to parent nodes. If the root node is split, the tree grows.
     *
     * @see rtree::Rtree::node::choose_leaf
     * @see rtree::Rtree::leaf::choose_leaf
     */
    void insert(std::initializer_list<T> entries)
    {
      insert(entries.begin(),entries.end());
    }

    void insert(const T & entry)
    {
      root->insert(entry);
    }

    template<class It>
    void insert(It first, It last)
    {
      while(first != last)
        insert(*(first++));
    }



    // TODO add deletion

  private:

    class node
    {
    public:
      node(std::shared_ptr<node> parent = nullptr) : parent(parent) {}

      /**
       * Function  recursively searches all child nodes which have a bonding box that overlaps with a given search area.
       * @param result vector containing entries that were found in the search area
       * @param S bonding box defining area to be searched
       */
      virtual void search_recursive(std::vector<T> &result, const geometry::box<T> &S) const
      {
        if (this->bounds.overlaps(S))
          for (const auto &child: this->children)
            child->search_recursive(result, S);
      }

      /**
       * Function finds the best suiting node from the children.
       * @param entry data to be inserted
       * @return pointer to the leaf node to which the data can be inserted
       */
      virtual void insert(const T &entry)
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
        best->insert(entry);
      }

      void add(std::shared_ptr<node> node)
      {
        children.emplace_back(node);
        // check for overflow of the node
        if (children.size() <= M)
          return;
        auto new_node = std::shared_ptr<Rtree::node>(A::template divide<Rtree::node>(*this));
        // change parent for all children of the new node
        for (const auto &n: new_node->children)
          n->parent = new_node;
      }

      virtual node * copy() const { return new node(parent); }

      // TODO add find_leaf (or reuse choose leaf)

    protected:
      geometry::box<T> bounds;
      std::shared_ptr<node> parent;

    private:
      std::vector<std::shared_ptr<node>> children;
    };

    class leaf : public node
    {
    public:

      leaf(std::shared_ptr<node> parent = nullptr) : node(parent)
      {
      }

      /**
       * Function finds entries that belong to the search area and adds them to result.
       * @param result vector containing entries that were found in the search area
       * @param S bonding box defining area to be searched
       */
      void search_recursive(std::vector<T> &result, const geometry::box<T> &S) const override
      {
        if (this->bounds.overlaps(S))
          for (auto const &entry: entries)
            if (S.contains(entry))
              result.push_back(entry);
      }

      /**
       * Inserts the leaf node to itself
       * @param entry
       * @return nullpointer, the parent class will return the
       */
      void insert(const T &entry) override
      {
        entries.push_back(entry);
        if (entries.size() <= M)
          return;
        auto new_node = std::shared_ptr<Rtree::node>(A::template divide<node>(*this));
        this->parent->add(new_node);
      }

      virtual node * copy() const { return new leaf(this->parent); }

    private:
      std::vector<T> entries;
    };

    static_assert(m <= M / 2,
                  "Minimum number of elements in an r-tree should be no more than half of the maximum number of "
                  "elements.");
    std::experimental::filesystem::path dest;
    std::shared_ptr<node> root;

  };
}

#endif //R_TREE_R_TREE_H
