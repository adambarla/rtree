#ifndef R_TREE_R_TREE_H
#define R_TREE_R_TREE_H

#include <cstdlib>
#include <cmath>
#include <experimental/filesystem>
#include <unordered_set>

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
      static std::vector<T> divide(std::vector<T> &data)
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
        static std::pair<int,int> pickSeeds(const std::vector<std::shared_ptr<T>> &data){
            size_t size = data.size();
            double** scores;
            double maxScore = -INFINITY;
            std::pair<int,int> bestPair(-1,-1);
            scores = new double*[size];
            for(int i = 0; i < size; i++)
                scores[i] = new double[size];

            for(int i = 0; i < size; i++){
                for(int j = 0; j < size; j++){
                    box box1 = data[i]->getBox();
                    box box2 = data[j]->getBox();
                    scores[i][j] = box1.area_covered_by_union(box2);
                    if(scores[i][j] > maxScore){
                        maxScore = scores[i][j];
                        bestPair.first = i;
                        bestPair.second = j;
                    }
                }
            }
            return bestPair;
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
          //checking the input
          static_assert(data.size() >= 2*m);

          //creating helper containers
          std::unordered_set<int> unassigned;
          std::unordered_set<int> group1;
          std::unordered_set<int> group2;

          //making all elements in vector unassigned
          for(int i = 0; i < data.size(); i++)
              unassigned.insert(i);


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
   * @tparam N number of dimensions of the bounding box
   * @tparam M maximum number of entries that fit to one node
   * @tparam m minimum number of entries in a node (default is M/2)
   * @tparam F function for node splitting (default is linear splitting)
   */
  template<typename T,
          const size_t N,
          const size_t M,
          const size_t m = M / 2,
          class A = algorithm::linear>
  class Rtree
  {
  public:

    class point
    {
    public:
      std::array<T, N> coord;
    };

    /**
     * Bounds data of type T of N dimensions.
     *
     * Bounding box defined by two arrays l and h of length N,
     * which represent N pairs of lower and upper bound of in each of N dimensions of the box.
     */
    class box
    {
    public:

      /**
       * Builds a bounding box from vector of N dimensional points
       * @param points
       */
      box(const std::vector<point> &points = std::vector<point>())
      {
        bool first = true;
        for (const auto &p: points)
          for (size_t i = 0; i < N; i++)
          {
            if (first)
            {
              l.coord[i] = p.coord[i];
              h.coord[i] = p.coord[i];
              first = false;
            }
            else if (l.coord[i] < p.coord[i])
              l.coord[i] = p.coord[i];
            else
              h.coord[i] = p.coord[i];
          }
      }

      /**
       * Builds a bounding box from a list of N constraints that represent bounds in each dimension.
       * @param list
       */
      box(const std::pair<T, T>(&list)[N])
      {
        for (size_t i = 0; i < N; i++)
        {
          l.coord[i] = list[i].first;
          h.coord[i] = list[i].second;
        }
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
       * Checks if a given point is inside of this box.
       * @param entry representing the given point
       * @return true if the point fits bounds in all N dimensions
       */
      bool contains(const point &entry) const
      {
        for (size_t i = 0; i < N; i++)
        {
          if (entry.coord[i] < l.coord[i] || entry.coord[i] > h.coord[i])
            return false;
        }
        return true;
      }

      /**
       * Calculates the "area" covered by the box in N dimensions.
       * @return area
       */
      double get_area() const
      {
        // TODO save area so its not calculated all the time and update it only on insert and delete
        double area = 1;
        for (size_t i = 0; i < N; i++)
        {
          area *= (h.coord[i] - l.coord[i]);
        }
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
        double ret = this->get_area() + b.get_area();
        double subtract = 1;

        for (size_t i = 0; i < N; i++)
        {
          double diff = (h.coord[i] - l.coord[i]) + (b.h.coord[i] - b.l.coord[i]) - (std::max(h.coord[i], b.h.coord[i]) -
                  std::min(l.coord[i], b.l.coord[i]));
          subtract *= diff;
        }
        return ret - subtract;
      }

      /**
       * Calculates the area that needs to be added to the box, so it covers the entry.
       *
       * If the return value is 0 the entry is already contained in the box.
       * @param entry
       * @return area
       */
      double area_covered_by_expansion(const point &entry) const
      {
        // TODO implement calculation of the expanded area (see definition)
        return 0;
      }

    private:
      point l, h;
    };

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
    std::vector<point> search(const box &S) const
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
      std::shared_ptr<node> node = root.insert(entry);
      // TODO if the insert causes root to split create new root node
    }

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
      virtual void insert(point &entry)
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

      // TODO add find_leaf (or reuse choose leaf)
      void add(std::shared_ptr<node> node)
      {
        // TODO implement node adding with split check
      }
    protected:
      box bounds;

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
      leaf(std::vector<point> &&points = std::vector<point>()) : node(), entries(move(points))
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
      void insert(point &entry) override
      {
        entries.push_back(entry);
        if (entries.size() <= M)
          return;
        auto new_node = std::shared_ptr<node>(new leaf(A::template divide<point>(entries)));
      }
    private:
      std::vector<point> entries;
    };

    static_assert(m >= M / 2,
                  "Minimum number of elements in an r-tree should be no more than half of the maximum number of "
                  "elements.");
    std::experimental::filesystem::path dest;
    std::shared_ptr<node> root;
  };
}

#endif //R_TREE_R_TREE_H
