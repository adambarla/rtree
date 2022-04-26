#ifndef R_TREE_ALGORITHM_H
#define R_TREE_ALGORITHM_H

#include <cstdlib>
#include <limits>
#include <unordered_set>
#include <memory>
#include "box.h"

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
    static T *divide(const T &data)
    {
      // TODO implementation of the linear splitting algorithm of type T
      //  type can be a node or a data. It is important to implement all functions for all types
      return data.copy();
    }
  };

  class quadratic
  {
  private:

    template<typename T>
    static std::pair<size_t, size_t> pickSeeds(const std::vector<T> &data)
    {
      size_t size = data.size();
      double maxScore = -std::numeric_limits<double>::infinity();
      std::pair<size_t, size_t> bestPair(SIZE_MAX, SIZE_MAX);
      for (size_t i = 0; i < size; i++)
      {
        geometry::box box1 = data[i]->get_box();
        for (size_t j = 0; j < size; j++)
        {
          geometry::box box2 = data[j]->get_box();
          double score = box1.area_covered_by_union(box2);
          if (score > maxScore)
          {
            maxScore = score;
            bestPair = {i, j};
          }
        }
      }
      return bestPair;
    }

    template<typename T>
    static int pickNext(const std::vector<T> &data, const geometry::box &box1, const geometry::box &box2, const
    std::unordered_set<size_t> &unassigned)
    {
      double maxDiff = -std::numeric_limits<double>::infinity();
      int best = -1;
      for (size_t i = 0; i < data.size(); i++)
      {
        if (unassigned.find(i) != unassigned.end())
        {
          double d1 = box1.area_covered_by_expansion(data[i]->get_box());
          double d2 = box2.area_covered_by_expansion(data[i]->get_box());
          double diff = std::abs(d1 - d2);
          if (diff > maxDiff)
          {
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
    template<typename T>
    static std::tuple<std::vector<T>, geometry::box, std::vector<T>, geometry::box> divide(std::vector<T> &data,
                                                                                           const size_t m)
    {
      //checking the input
      assert(data.size() >= 2 * m);

      //creating helper containers
      std::unordered_set<size_t> unassigned;
      std::unordered_set<size_t> group1;
      std::unordered_set<size_t> group2;

      //making all elements in vector unassigned
      for (size_t i = 0; i < data.size(); i++)
        unassigned.insert(i);

      //picking two seeds and adding them to ther own groups
      std::pair<size_t, size_t> seeds = pickSeeds<T>(data);
      unassigned.erase(seeds.first);
      unassigned.erase(seeds.second);
      group1.insert(seeds.first);
      group2.insert(seeds.second);

      //each group gets created its own box based on its seed
      geometry::box box1 = data[seeds.first]->get_box();
      geometry::box box2 = data[seeds.second]->get_box();

      //we will be adding elements until all are added or until something else happens
      while (unassigned.size() != 0)
      {
        //if group1 need all remaining elements to fulfill minimum constraint, add them
        if (group1.size() + unassigned.size() == m)
        {
          for (auto const &x: unassigned)
            group1.insert(x);
          unassigned.clear();
          break;
        }
        //same but with group two
        if (group2.size() + unassigned.size() == m)
        {
          for (auto const &x: unassigned)
            group2.insert(x);
          unassigned.clear();
          break;
        }
        //uses pickNext to choose next element
        int chosen = pickNext<T>(data, box1, box2, unassigned);

        //calculates the enlargement of each of the two boex needed
        double diff1 = box1.area_covered_by_expansion(data[chosen]->get_box());
        double diff2 = box2.area_covered_by_expansion(data[chosen]->get_box());

        //chooses the best out of the two of them, first based on the expansion, then area, then size and then just chooses the second one
        //can be done with shorter code without all the checks, but the document says this is how its done
        if (diff1 < diff2)
        {
          group1.insert(chosen);
          box1.expand(data[chosen]->get_box());
        }
        else if (diff2 < diff1)
        {
          group2.insert(chosen);
          box2.expand(data[chosen]->get_box());
        }
        else if (box1.get_area() < box2.get_area())
        {
          group1.insert(chosen);
          box1.expand(data[chosen]->get_box());
        }
        else if (box2.get_area() < box1.get_area())
        {
          group2.insert(chosen);
          box2.expand(data[chosen]->get_box());
        }
        else if (group1.size() < group2.size())
        {
          group1.insert(chosen);
          box1.expand(data[chosen]->get_box());
        }
        else
        {
          group2.insert(chosen);
          box2.expand(data[chosen]->get_box());
        }
        unassigned.erase(chosen);
      }
      //moves all the elements from sets to vectors
      std::vector<T> output1;
      std::vector<T> output2;
      for (size_t i = 0; i < data.size(); i++)
      {
        if (group1.find(i) != group1.end())
          output1.emplace_back(data[i]);
        else
          output2.emplace_back(data[i]);
      }
      return {output1, box1, output2, box2};
    }
  };
}

#endif //R_TREE_ALGORITHM_H
