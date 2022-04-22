#ifndef R_TREE_ALGORITHM_H
#define R_TREE_ALGORITHM_H

#include <cstdlib>
#include <limits>
#include <memory>
#include "geometry.h"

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
    static T * divide(const T & data)
    {
      // TODO implementation of the linear splitting algorithm of type T
      //  type can be a node or a data. It is important to implement all functions for all types
      return data.copy();
    }
  };

  class quadratic
  {
  private:

    template<typename T, const size_t m>
    static std::pair<size_t, size_t> pickSeeds(const std::vector<geometry::box<T>> & data)
    {
      size_t size = data.size();
      double maxScore = -std::numeric_limits<double>::infinity();
      std::pair<size_t, size_t> bestPair(SIZE_MAX, SIZE_MAX);
      for (size_t i = 0; i < size; i++)
      {
        geometry::box<T> box1 = data[i];
        for (size_t j = 0; j < size; j++)
        {
          geometry::box<T> box2 = data[j];
          double score = box1.area_covered_by_union(box2);
          if (score > maxScore)
          {
            maxScore = score;
            bestPair = {i,j};
          }
        }
      }
      return bestPair;
    }

    template<typename T, const size_t m, typename I>
    static size_t pickNext(const std::vector<geometry::box<T>> & data,
                        const geometry::box<I> & box1,
                        const geometry::box<I> & box2,
                        const std::unordered_set<int>& unassigned){
      double maxDiff = -std::numeric_limits<double>::infinity();
      int best = -1;
      for(int i = 0; i < data->size(); i++){
        if(unassigned.find(i) == unassigned.end()){
          double d1 =  box1.area_covered_by_expansion(data[i]);
          double d2 =  box2.area_covered_by_expansion(data[i]);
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
    static std::pair<std::vector<geometry::box<T>>, std::vector<geometry::box<T>>> divide(const std::vector<geometry::box<T>> & data)
    {
      //checking the input
      assert(data.size() >= 2*m);

      //creating helper containers
      std::unordered_set<size_t> unassigned;
      std::unordered_set<size_t> group1;
      std::unordered_set<size_t> group2;

      //making all elements in vector unassigned
      for(size_t i = 0; i < data->size(); i++)
        unassigned.insert(i);

      //picking two seeds and adding them to their own groups
      std::pair<size_t, size_t> seeds = pickSeeds<T, m>(data);
      unassigned.erase(seeds.first);
      unassigned.erase(seeds.second);
      group1.insert(seeds.first);
      group2.insert(seeds.second);

      //each group gets created its own box based on its seed
      geometry::box<T> box1 = data[seeds.first];
      geometry::box<T> box2 = data[seeds.second];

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

        //calculates the enlargement of each of the two boex needed
        double diff1 = box1.area_covered_by_expansion(data[chosen]);
        double diff2 = box2.area_covered_by_expansion(data[chosen]);

        //chooses the best out of the two of them, first based on the expansion, then area, then size and then just chooses the second one
        //can be done with shorter code without all the checks, but the document says this is how its done
        if(diff1 < diff2){
          group1.insert(chosen);
          box1.expand(data[chosen]);
        }
        else if(diff2 < diff1){
          group2.insert(chosen);
          box2.expand(data[chosen]);
        }
        else if(box1.get_area() < box2.get_area()){
          group1.insert(chosen);
          box1.expand(data[chosen]);
        }
        else if(box2.get_area() < box1.get_area()){
          group2.insert(chosen);
          box2.expand(data[chosen]);
        }
        else if(group1.size() < group2.size()){
          group1.insert(chosen);
          box1.expand(data[chosen]);
        }
        else{
          group2.insert(chosen);
          box2.expand(data[chosen]);
        }
        unassigned.erase(chosen);
      }

      //moves all the elements from sets to vectors
      std::vector<geometry::box<T>> output1;
      std::vector<geometry::box<T>> output2;
      for(int i = 0 ; i < data.size(); i++){
        if(group1.find(i) != group1.end())
          output1.push_back(data[i]);
        else
          output2.push_back(data[i]);
      }
      return std::make_pair<>(output1, output2);
    }
  };
}

#endif //R_TREE_ALGORITHM_H
