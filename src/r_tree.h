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
#include <queue>
#include "nodes.h"
#include "geometry.h"
#include "algorithm.h"

// reference https://dl.acm.org/doi/epdf/10.1145/971697.602266

namespace rtree
{
  using id_t = size_t;

  /**
   * @tparam A class implementing a static function for node splitting
   */
  template<class A = algorithm::quadratic>
  class Rtree
  {
  public:

    Rtree(size_t n, size_t page_size, double fill = 0, std::experimental::filesystem::path path = "./rtree.bin") :
            tree_h{n, page_size, fill, 0, 0}
    {
      open_file(path);
      file.write((char *) (&tree_header), sizeof(tree_header));
      if (!file.good())
        throw std::runtime_error("failed to create rtree");
    }

    Rtree(std::experimental::filesystem::path path = "./rtree.bin")
    {
      open_file(path);
      file.read((char *) (&tree_header), sizeof(tree_header));
      if (!file.good())
        throw std::runtime_error("failed to read rtree");
    }

    ~Rtree()
    {
      file.seekp(0);
      file.write((char *) (&tree_header), sizeof(tree_header));
      for(auto & n : cache)
        save_node(n);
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
    std::vector<geometry::point> search(const geometry::box &S) const
    {
      std::vector<geometry::point> result;
      search_recursive(get_node(tree_header.root), result, S);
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
      insert_recursive(get_node(tree_header.root),std::shared_ptr<node>(),entry);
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

    struct __attribute__((packed)) tree_h
    {
      const size_t N;
      const size_t PAGE_SIZE;
      const double FILL;
      id_t root;
      id_t size;
    };

    void open_file(std::experimental::filesystem::path path)
    {
      file.open(path);
      if (!file.is_open())
        throw std::invalid_argument("cannot open file at " + path.string());
    }

    /**
     * Function moves the input indicator in the file so the page with id can be read
     * @param id
     */
    void seek_write(id_t id)
    {
      file.seekp(std::fstream::beg + sizeof(tree_header) + id * tree_header.PAGE_SIZE);
    }

    /**
     * Function moves the output indicator in the file so the page with id can be read
     * @param id
     */
    void seek_read(id_t id)
    {
      file.seekg(std::fstream::beg + sizeof(tree_header) + id * tree_header.PAGE_SIZE);
    }

    std::shared_ptr<node> read_node(id_t id)
    {
      if (!file.is_open())
        throw std::runtime_error("failed to read node");

      seek_read(id);
      node::node_h node_header{};
      file.read((char *) (&node_header), sizeof(node_header));
      std::shared_ptr<node> n(node_header.t == node::type::INNER ?
                              (node *) new inner_node(id) :
                              (node *) new leaf_node(id));
      n->load(node_header, file);
      return n;
    }

    void save_node(const std::shared_ptr<node> &n)
    {
      if (!file.is_open())
        throw std::runtime_error("failed to save node");

      seek_write(n->header.id);
      n->save(file);
    }

    /**
     *
     * @param curr
     * @param result
     * @param S
     */
    void search_recursive(const std::shared_ptr<node> &curr,
                          std::vector<geometry::point> &result,
                          const geometry::box &S)
    {
      curr->add_points(result, S);
      for (auto const &child: curr->get_children())
        search_recursive(get_node(child), result, S);
    }

    /**
     * Inserts the leaf node to itself
     * @param entry
     * @return nullpointer, the parent class will return the
     */
    void insert_recursive(const std::shared_ptr<node> &n,
                          const std::shared_ptr<node> &parent,
                          const geometry::point&entry)
    {
      std::shared_ptr<node> best = choose_child(n->get_children());
      if (!best)
        n->insert(entry);
      else
        insert_recursive(best,n, entry);

      size_t max_size = n->maximum_size(tree_header.PAGE_SIZE);
      size_t min_size = max_size * tree_header.FILL / 100.0;
      if (n->size() <= max_size)
        return;

      std::shared_ptr<node> node_1, node_2;
      std::tie(node_1, node_2) = A::divide(*this, min_size);
      update_node(node_1);
      add_node(node_2);

      if(!parent)
      {
        auto * inner = new inner_node();
        inner->add_child(node_1->header.id);
        inner->add_child(node_2->header.id);
        std::shared_ptr<node> new_root(inner);
        tree_header.root = add_node(new_root);

      }
      else
      {
        ((inner_node*)(parent.get()))->add_child(node_2->header.id);
      }
    }

    std::shared_ptr<node> choose_child(const std::vector<std::shared_ptr<node>> &children,
                                       const geometry::point &entry)
    {
      std::shared_ptr<node> best_node = nullptr;
      double best_area = std::numeric_limits<double>::infinity();
      for (const auto &child_node: children)
      {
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

    tree_h tree_header;
    std::experimental::filesystem::path dest;
    std::fstream file;
    std::size_t cache_max = 5; // 2000
    std::unordered_map<id_t, std::shared_ptr<node>> cache;
    std::queue<id_t> queue;

    std::shared_ptr<node> get_node(id_t id)
    {
      //if such an element exist inside, simply return it and move the id to the back of the queue
      if (cache.find(id) != cache.end())
        return cache.at(id);

      //the node is not loaded, therefore we need to load it
      //if there is no space in the cache, remove the one not accessed for the longest
      if (cache.size() >= cache_max)
      {
        save_node(queue.front());
        queue.pop();
        cache.erase(queue.front());
      }
      //load the wanted node and save it to the cache
      queue.push(id);
      return cache[id] = read_node(id);
    }

    id_t add_node(std::shared_ptr<node> node){
        node->header.id = tree_header.size++;
        update_node(node);
        return node->header.id;
    }

    void update_node(std::shared_ptr<node> node){
        if(cache.find(node->header.id) != cache.end())
            cache[node->header.id] = node;
        else{
            //insertnem do cache
            if(cache.size() >= cache_max){
                save_node(queue.front());
                queue.pop();
                cache.erase(queue.front());
            }
            queue.push(node->header.id);
            cache[node->header.id] = node;
        }
    }


  };
}

#endif //R_TREE_R_TREE_H
