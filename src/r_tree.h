#ifndef R_TREE_R_TREE_H
#define R_TREE_R_TREE_H

#include <cstdlib>
#include <cmath>
#include <vector>
#include <array>
#include <memory>
#include <experimental/filesystem>
#include <unordered_set>
#include <fstream>
#include <unordered_map>
#include <list>
#include "geometry.h"
#include "algorithm.h"

// reference https://dl.acm.org/doi/epdf/10.1145/971697.602266

namespace rtree
{
  using id_t = size_t;

  /**
   * @tparam A class implementing a static function for node splitting
   */
  template<class A = algorithm::linear>
  class Rtree
  {
  public:

    Rtree(size_t n, size_t page_size, std::experimental::filesystem::path path = "./rtree.bin") : tree_h(
            {n, page_size, 0, 0})
    {
      open_file(path);
      file.write((char *) (&tree_h), sizeof(tree_h));
      if (!file.good())
        throw std::runtime_error("failed to create rtree");
    }

    Rtree(std::experimental::filesystem::path path = "./rtree.bin")
    {
      open_file(path);
      file.read((char *) (&tree_h), sizeof(tree_h));
      if (!file.good())
        throw std::runtime_error("failed to read rtree");
    }

    ~Rtree()
    {
      file.close();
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
    std::vector<geometry::point> search(const geometry::box<geometry::point> &S) const
    {
      std::vector<geometry::point> result;
      search_inner(get_node(tree_h.root), result, S);
      return result;
    }

    // add_points(std::vector<geometry::point> &result, const geometry::box<geometry::point> &S)
    // virtual std::vector<id_t> get_children() const
    void search_inner(std::shared_ptr<node> curr,std::vector<geometry::point>& result, const geometry::box<geometry::point> &S){
        curr->add_points(result, S);
        std::vector<id_t> children = curr->get_children();
        for(auto const & child : children)
            search_inner(get_node(child), result, S);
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

    void insert(const geometry::point &entry)
    {
      // TODO
    }

    template<class It>
    void insert(It first, It last)
    {
      while (first != last)
        insert(*(first++));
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
      geometry::point near = getNear(entry);
      double distance = entry.getDistance(near);
      while (returned.size() <= k)
      {
        returned = search(entry.areaByDistance(distance));
        distance *= 2;
      }
      //lets say, that i do have these entries and there are at least k+1 of them
      //remove the entry
      for (size_t i = 0; i < returned.size(); i++)
      {
        if (entry.getDistance(returned[i]) == 0)
        {
          returned.erase(i);
          break;
        }
      }
      std::vector<T> nearest;
      for (int i = 0; i < k; i++)
      {
        size_t best;
        double min = std::numeric_limits<double>::infinity();
        for (int j = 0; j < returned.size(); j++)
        {
          double distance = entry.getDistance(returned[i]);
          if (distance < min)
          {
            min = distance;
            best = j;
          }
        }
        nearest.push_back(returned[best]);
        returned.erase(best);
      }
      return nearest;
    }

    // TODO add deletion

  private:

    enum type
    {
      LEAF,
      NODE,
    };

    struct __attribute__((packed)) tree_h
    {
      const size_t N;
      const size_t PAGE_SIZE;
      id_t root;
      id_t size;
    };

    struct __attribute__((packed)) node_h
    {
      type t;
      size_t size;
      id_t id;
      id_t parent;
    };

    class node
    {
    public:
      node_h header;
      geometry::box<geometry::point> bounds;
      virtual void add_points(std::vector<geometry::point> &result, const geometry::box<geometry::point> &S) const
      {
      }
      virtual std::vector<id_t> get_children() const
      {
        return children;
      }
      virtual void load(node_h &&h, geometry::box<geometry::point> && b, std::fstream &s, size_t dimension)
      {
        header = std::move(h);
        bounds = std::move(b);
        id_t tmp;
        children.clear();
        for (size_t i = 0; i < header.size; ++i)
        {
          s.read((char *) (&tmp), sizeof(tmp));
          children.push_back(tmp);
        }
      }
    private:
      std::vector<id_t> children;
    };

    class leaf : public node
    {
      void add_points(std::vector<geometry::point> &result, const geometry::box<geometry::point> &S) const override
      {
        if (this->bounds.overlaps(S))
          for (auto const &p: points)
            if (S.contains(p))
              result.push_back(p);
      }
      std::vector<id_t> get_children() const override
      {
        return {};
      }
      void load(node_h &&h, geometry::box<geometry::point> && b, std::fstream &s, size_t dimension) override
      {
        this->header = std::move(h);
        this->bounds = std::move(b);

        this->points.clear();
        for (size_t i = 0; i < this->header.size; ++i)
        {
          int tmp;
          std::vector<int> tmp_point;
          for (size_t j = 0; j < dimension; ++j)
          {
            file.read((char *) (&tmp), sizeof(tmp));
            tmp_point.push_back(tmp);
          }
          points.emplace_back(tmp_point);
        }
      }
    private:
      std::vector<geometry::point> points;
    };

    std::shared_ptr<node> read_node(id_t id)
    {
      if (!file.is_open())
        throw std::runtime_error("failed to read node");

      file.seekg(std::fstream::beg + id * tree_header.PAGE_SIZE);

      node_h header;
      file.read((char *) (&header), sizeof(header));
      std::shared_ptr<node> n(header.t == NODE ? new node() : new leaf());

      std::vector<int> l, h;
      int tmp;
      for (size_t i = 0; i < tree_header.N; ++i)
      {
        file.read((char *) (&tmp), sizeof(tmp));
        l.push_back(tmp);
      }
      for (size_t i = 0; i < tree_header.N; ++i)
      {
        file.read((char *) (&tmp), sizeof(tmp));
        h.push_back(tmp);
      }
      auto bounds = geometry::box<geometry::point>(geometry::point(move(l)), geometry::point(move(h)));

      n->load(header, bounds, file, tree_header.N);
    }

    void save_node(std::shared_ptr<node> n)
    {
      if (!file.is_open())
        throw std::runtime_error("failed to save node");
      file.read((char *) (&(n->node_h)), sizeof(n->node_h));

      n->children = std::vector<id_t>(n->node_h.size);
      for (size_t i = 0; i < n->node_h.size; ++i)
        file.read((char *) (&(n->children[i])), sizeof(n->children[i]));

      std::vector<int> l, h;
      int tmp;
      for (size_t i = 0; i < tree_h.N; ++i)
      {
        file.read((char *) (&tmp), sizeof(tmp));
        l.push_back(tmp);
      }
      for (size_t i = 0; i < tree_h.N; ++i)
      {
        file.read((char *) (&tmp), sizeof(tmp));
        h.push_back(tmp);
      }
      n->bounds = geometry::box<geometry::point>(geometry::point(move(l)), geometry::point(move(h)));
      return n;
    }

    /**
     * Function finds entries that belong to the search area and adds them to result.
     * @param result vector containing entries that were found in the search area
     * @param S bonding box defining area to be searched
     */
    void search_recursive(std::vector<T> &result, const geometry::box<T> &S) const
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
    void insert(const T &entry)
    {
      entries.push_back(entry);
      if (entries.size() <= M)
        return;
      // get vector of boxes

      auto new_node = std::shared_ptr<Rtree::node>(A::template divide<node>(*this));
      this->parent->add(new_node);
    }

    tree_h tree_header;
    std::experimental::filesystem::path dest;
    std::fstream file;
    std::size_t cache_max;
    std::unordered_map<id_t, std::shared_ptr<node>> cache;
    std::list<id_t> queue;

    void open_file(std::experimental::filesystem::path path)
    {
      file.open(path);
      if (!file.is_open())
        throw std::invalid_argument("cannot open file at " + path.string());
    }

    std::shared_ptr<node> get_node(id_t id)
    {
      //if such an element exist inside, simply return it and move the id to the back of the queue
      if (cache.find(id) != cache.end())
      {
        queue.remove(id);
        queue.push_back(id);
        return cache.at(id);
      }
      //the node is not loaded, therefore we need to load it
      //if there is no space in the cache, remove the one not accessed for the longest
      if (cache.size() == cache_max)
      {
        cache.erase(queue.front());
        queue.pop_front();
      }
      //load the wanted node and save it to the cache
      std::shared_ptr<node> inserted = read_node(id);
      queue.push_back(id);
      cache[id] = inserted;
      return inserted;
    }
  };
}

#endif //R_TREE_R_TREE_H
