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

// reference https://dl.acm.org/doi/epdf/10.1145/971697.602266

namespace rtree
{
  namespace algorithm
  {
    class linear
    {
    public:
      /**
       * Algorithm for splitting a vector of T types into two parts in linear time.
       * @tparam T data type in the vector
       * @param data vector of T types
       * @return new vector containing some of the entries from the original vector, from which they are removed
       */
      template<typename T>
      static std::vector<T> divide(std::vector<std::shared_ptr<T>> &data)
      {
        // TODO implementation of the linear splitting algorithm of type T
        //  type can be a node or a data. It is important to implement all functions for all types
        return std::vector<T>();
      }
    };

    class quadratic
    {
    private:

      template<typename T, const size_t m>
      static std::pair<int, int> pickSeeds(const std::vector<std::shared_ptr<T>> &data)
      {
        size_t size = data.size();
        double **scores;
        double maxScore = -std::numeric_limits<double>::infinity();
        std::pair<int, int> bestPair(-1, -1);
        scores = new double *[size];
        for (int i = 0; i < size; i++)
          scores[i] = new double[size];

        for (int i = 0; i < size; i++)
        {
          for (int j = 0; j < size; j++)
          {
            box<T,N> box1 = data[i].getBox();
            box box2 = data[j].getBox();
            scores[i][j] = box1.area_covered_by_union(box2);
            if (scores[i][j] > maxScore)
            {
              maxScore = scores[i][j];
              bestPair.first = i;
              bestPair.second = j;
            }
          }
        }
        return bestPair;
      }
            for(int i = 0; i < size; i++){
                for(int j = 0; j < size; j++){
                    box box1 = data[i]->getBox();
                    box box2 = data[j]->getBox();
                    smergecores[i][j] = box1.area_covered_by_union(box2);
                    if(scores[i][j] > maxScore){
                        maxScore = scores[i][j];
                        bestPair.first = i;
                        bestPair.second = j;
                    }
                }
            }
        }

        template<typename T, const size_t m>
        static int pickNext(const std::vector<std::shared_ptr<T>> & data, const box & box1, const box & box2, const std::unordered_set<int>& unassigned){
            double maxDiff = -INFINITY;
            int best = -1;
            for(int i = 0; i < data.size(); i++){
                if(unassigned.find(i) == unassigned.end()){
                    double d1 = box1.get_area() - box1.area_covered_by_expansion(data[i]->getBox());
                    double d2 = box2.get_area() - box2.area_covered_by_expansion(data[i]->getBox());
                    double diff = abs(d1 - d2);
                    if(diff > maxDiff){
                        maxDiff = diff;
                        best = i;
                    }
                }
            }
            return best;
        }
    public:
      /**
      * Algorithm for splitting a vector of T types into two parts in quadratic time.
      * @tparam T data type in the vector
      * @param data vector of T types
      * @return new vector containing some of the entries from the original vector, from which they are removed
      */
      template<typename T, const size_t m>
      static std::vector<T> divide(std::vector<std::shared_ptr<T>> &data)
      {
        static_assert(data.size() >= 2 * m);
        std::unordered_set<int> unassigned;
        std::unordered_set<int> group1;
        std::unordered_set<int> group2;
        for (int i = 0; i < data.size(); i++)
          unassigned.insert(i);
          //checking the input
          static_assert(data.size() >= 2*m);

          //creating helper containers
          std::unordered_set<int> unassigned;
          std::unordered_set<int> group1;
          std::unordered_set<int> group2;

          //making all elements in vector unassigned
          for(int i = 0; i < data.size(); i++)
              unassigned.insert(i);

        std::pair<int, int> seeds = pickSeeds<T, m>(data);
        unassigned.erase(seeds.first);
        unassigned.erase(seeds.second);

          //picking two seeds and adding them to theri own groups
          std::pair<int,int> seeds = pickSeeds<T, m>(data);
          unassigned.erase(seeds.first);
          unassigned.erase(seeds.second);
          group1.insert(seeds.first);
          group1.insert(seeds.second);

          //each group gets created its own box based on its seed
          box box1 = data[seeds.first]->getBox();
          box box2 = data[seeds.second]->getBox();

          //we will be adding elements until all are added or until something else happens
          while(unassigned.size() != 0){
              //if group1 need all remaining elements to fulfill minimum constraint, add them
              if(group1.size() + unassigned.size() == m){
                  for(auto const & x : unassigned)
                      group1.insert(x);
                  unassigned.clear();
                  break;
              }
              //same but with group two
              if(group2.size() + unassigned.size() == m){
                  for(auto const & x : unassigned)
                      group2.insert(x);
                  unassigned.clear();
                  break;
              }
              //uses pickNext to choose next element
              int chosen = pickNext(data, box1, box2);
              //najdi to najlepsie na pridanie, takze lets go

              //calculates the enlargement of each of the two boex needed
              double diff1 = box1.get_area() - box1.area_covered_by_expansion(data[chosen]->getBox());
              double diff2 = box2.get_area() - box2.area_covered_by_expansion(data[chosen]->getBox());

              //chooses the best out of the two of them, first based on the expansion, then area, then size and then just chooses the second one
              //can be done with shorter code without all the checks, but the document says this is how its done
              if(diff1 < diff2){
                  group1.insert(chosen);
                  box1.expand(data[chosen]->getBox());
              }
              else if(diff2 < diff1){
                  group2.insert(chosen);
                  box2.expand(data[chosen]->getBox());
              }
              else if(box1.get_area() < box2.get_area()){
                  group1.insert(chosen);
                  box1.expand(data[chosen]->getBox());
              }
              else if(box2.get_area() < box.get_area()){
                  group2.insert(chosen);
                  box2.expand(data[chosen]->getBox());
              }
              else if(group1.size() < group2.size()){
                  group1.insert(chosen);
                  box1.expand(data[chosen]->getBox());
              }
              else{
                  group2.insert(chosen);
                  box2.expand(data[chosen]->getBox());
              }
              unassigned.erase(chosen);
          }

          //moves all the elements from sets to vectors
          std::vector<std::shared_ptr<T>> output;
          std::vector<std::shared_ptr<T>> dataChanged;
          for(int i = 0 ; i < data.size(); i++){
              if(group1.find(i) != group1.end())
                  output.push_back(data[i]);
              else
                  dataChanged.push_back(data[i]);
          }
          //moves one group to teh parameter vector and the other to be returned
          //the boxes are forgotten, we do not consider them neede, they can be calculated fairly easily
          data.clear();
          for(auto const & x : dataChanged)
              data.push_back(x);
          return output;
      }
    };
  }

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
      std::vector<point> result;
      root->search_recursive(result, S);
      return result;
    }

    /**
     * Inserting a new entry.
     *
     * The new entry is inserted to one of the leaf nodes. If the node overflows, it's be split
     * and the split propagates to parent nodes. If the root node is split, the tree grows.
     *
     * @see rtree::Rtree::node::choose_leaf
     * @see rtree::Rtree::leaf::choose_leaf
     */
    void insert(const point &entry)
    {
      root->insert(entry);
      // TODO if the insert causes root to split create new root node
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
      virtual void search_recursive(std::vector<point> &result, const box &S) const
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
      virtual void insert(const point &entry)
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
        auto new_node = std::shared_ptr<Rtree::node>(new Rtree::node(A::template divide<Rtree::node>(children)));
        // change parent for all children of the new node
        for (const auto &n: new_node->children)
          n->parent = new_node.get();
      }

      // TODO add find_leaf (or reuse choose leaf)

    protected:
      box bounds;
      std::shared_ptr<node> parent;

    private:
      std::vector<std::shared_ptr<node>> children;
    };

    class leaf : public node
    {
    public:
      /**
       * Constructor for node splitting for easy construction from vector of points.
       * @param points
       */
      leaf(std::vector<point> &&points = std::vector<point>(),
           std::shared_ptr<node> parent = nullptr) : node(parent), entries(move(points))
      {
      }

      /**
       * Function finds entries that belong to the search area and adds them to result.
       * @param result vector containing entries that were found in the search area
       * @param S bonding box defining area to be searched
       */
      void search_recursive(std::vector<point> &result, const box &S) const override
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
      void insert(const point &entry) override
      {
        entries.push_back(entry);
        if (entries.size() <= M)
          return;
        auto new_node = std::shared_ptr<Rtree::node>(new leaf(A::template divide<point>(entries), this->parent));
        this->parent->add(new_node);
      }

    private:
      std::vector<point> entries;
    };

    static_assert(m <= M / 2,
                  "Minimum number of elements in an r-tree should be no more than half of the maximum number of "
                  "elements.");
    std::experimental::filesystem::path dest;
    std::shared_ptr<node> root;
  };
}

#endif //R_TREE_R_TREE_H
