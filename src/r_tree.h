#ifndef R_TREE_R_TREE_H
#define R_TREE_R_TREE_H

#include <cstdlib>
#include <cmath>
#include <vector>
#include <array>
#include <memory>

#include "nodes.h"
#include "box.h"
#include "point.h"
#include "algorithm.h"
#include "dao.h"

// reference https://dl.acm.org/doi/epdf/10.1145/971697.602266

namespace rtree
{
  /**
   * @tparam A class implementing a static function for node splitting
   */
  class Rtree
  {
  public:

    Rtree(size_t n, size_t page_size, double fill = 0, std::experimental::filesystem::path path = "./rtree.bin")
            : dao(new rtree_dao(path))
    {
      dao->header = {n, page_size, fill, 0, 0};
    }

    Rtree(std::experimental::filesystem::path path = "./rtree.bin")
            : dao(new rtree_dao(path))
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
    std::vector<geometry::point> search(const geometry::box &S) const
    {
      std::vector<geometry::point> result;
      search_recursive(dao->get_node(dao->header.root), result, S);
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
    void insert(std::initializer_list<geometry::point> entries)
    {
      insert(entries.begin(), entries.end());
    }

    template<class It>
    void insert(It first, It last)
    {
      while (first != last)
        insert(*(first++));
    }

    void insert(const geometry::point &entry)
    {
      insert_recursive(dao->get_node(dao->header.root), std::shared_ptr<node>(), entry);
    }

    std::vector<geometry::point> find_nearest(const geometry::point &entry, const size_t k)
    {
      //i want to find such a range, that more than k elements are inside it, including our entry
      //how should i do that?
      //maybe just try increasing the ranges so there are some that are good
      //get some that has at least the entry and some other
      //their distance will determine the size of the first area
      //try slowly increasing this area until there are at least k elements inside other than entry
      //this is the area we will be searching for
      std::vector<geometry::point> returned;
      geometry::point near = get_near(entry);
      double distance = entry.get_distance(near);
      while (returned.size() <= k)
      {
        returned = search(entry.area_by_distance(distance));
        distance *= 2;
      }
      //lets say, that i do have these entries and there are at least k+1 of them
      //remove the entry
      for (size_t i = 0; i < returned.size(); i++)
      {
        if (entry.get_distance(returned[i]) == 0)
        {
          returned.erase(returned.begin() + i);
          break;
        }
      }
      std::vector<geometry::point> nearest;
      for (int i = 0; i < k; i++)
      {
        size_t best;
        double min = std::numeric_limits<double>::infinity();
        for (int j = 0; j < returned.size(); j++)
        {
          double distance = entry.get_distance(returned[i]);
          if (distance < min)
          {
            min = distance;
            best = j;
          }
        }
        nearest.push_back(returned[best]);
        returned.erase(returned.begin() + best);
      }
      return nearest;
    }

    // TODO add deletion

  private:
    std::shared_ptr<rtree_dao> dao;

    void search_recursive(const std::shared_ptr<node> &curr,
                          std::vector<geometry::point> &result,
                          const geometry::box &S)
    {
      curr->add_points(result, S);
      for (auto const &child: curr->get_children())
        search_recursive(dao->get_node(child), result, S);
    }

    void insert_recursive(const std::shared_ptr<node> &n,
                          const std::shared_ptr<node> &parent,
                          const geometry::point &entry)
    {
      std::shared_ptr<node> best = choose_child(n->get_children(),entry);
      if (!best)
        n->insert(entry);
      else
        insert_recursive(best, n, entry);

      size_t max_size = n->maximum_size(dao->header.PAGE_SIZE);
      size_t min_size = max_size * dao->header.FILL / 100.0;
      if (n->size() <= max_size)
        return;


      std::shared_ptr<node> new_node = n->divide(dao,min_size);
      dao->add_node(new_node);

      if (!parent)
      {
        auto *inner = new inner_node();
        inner->add_child(new_node->header.id);
        inner->add_child(n->header.id);
        std::shared_ptr<node> new_root(inner);
        dao->header.root = dao->add_node(new_root);
      }
      else
        ((inner_node *) (parent.get()))->add_child(new_node->header.id);

    }

    std::shared_ptr<node> choose_child(const std::vector<size_t> &children,
                                       const geometry::point &entry)
    {
      std::shared_ptr<node> best_node = nullptr;
      double best_area = std::numeric_limits<double>::infinity();
      for (const auto &child: children)
      {
        std::shared_ptr<node> child_node = dao->get_node(child);
        double tmp_area = child_node->bounds.area_covered_by_expansion(entry);
        if (best_area > tmp_area
            || (best_area == tmp_area && best_node->bounds.get_area() > child_node->bounds.get_area())
            || (best_area == tmp_area && best_node->bounds.get_area() == child_node->bounds.get_area() &&
                best_node->size() > child_node->size()))
        {
          best_area = tmp_area;
          best_node = child_node;
        }
      }
      return best_node;
    }
  };
}

#endif //R_TREE_R_TREE_H
