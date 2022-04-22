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

namespace rtree {
    using id_t = size_t;

    /**
     * @tparam A class implementing a static function for node splitting
     */
    template<typename T,
            class A = algorithm::linear>
    class Rtree {
    public:

        Rtree(size_t n, size_t page_size, std::experimental::filesystem::path path = "./rtree.bin") : tree_h(
                {n, page_size, 0, 0}) {
            open_file(path);
            file.write(std::reinterpret_pointer_cast<char *>(&tree_h), size_of(tree_h));
            if (!file.good())
                throw std::runtime_error("failed to create rtree");
        }

        Rtree(std::experimental::filesystem::path path = "./rtree.bin") {
            open_file(path);
            file.read(std::reinterpret_pointer_cast<char *>(&tree_h), size_of(tree_h));
            if (!file.good())
                throw std::runtime_error("failed to read rtree");
        }

        ~Rtree() {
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
        std::vector<T> search(const geometry::box<T> &S) const {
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
        void insert(std::initializer_list<T> entries) {
            insert(entries.begin(), entries.end());
        }

        void insert(const T &entry) {
            root->insert(entry);
        }

        template<class It>
        void insert(It first, It last) {
            while (first != last)
                insert(*(first++));
        }

        std::vector<T> findNearest(const T &entry, const size_t k){
            //i want to find such a range, that more than k elements are inside it, including our entry
            //how should i do that?
            //maybe just try increasing the ranges so there are some that are good
            //get some that has at least the entry and some other
            //their distance will determine the size of the first area
            //try slowly increasing this area until there are at least k elements inside other than entry
            //this is the area we will be searching for
            std::vector<T> returned;
            T near = getNear(entry);
            double distance = entry.getDistance(near);
            while(returned.size() <= k){
                returned = search(entry.areaByDistance(distance));
                distance *= 2;
            }
            //lets say, that i do have these entries and there are at least k+1 of them
            //remove the entry
            for(size_t i = 0; i < returned.size(); i++){
                if(entry.getDistance(returned[i]) == 0){
                    returned.erase(i);
                    break;
                }
            }
            std::vector<T> nearest;
            for(int i = 0; i < k; i++){
                size_t best;
                double min = std::numeric_limits<double>::infinity();
                for(int j = 0; j < returned.size(); j++){
                    double distance = entry.getDistance(returned[i]);
                    if(distance < min){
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


        enum type {
            LEAF,
            NODE,
        };

        class node {
        public:
            node(id_t id, std::shared_ptr<node> parent = nullptr) : id(id), parent(parent) {}

            /**
             * Function  recursively searches all child nodes which have a bonding box that overlaps with a given search area.
             * @param result vector containing entries that were found in the search area
             * @param S bonding box defining area to be searched
             */
            virtual void search_recursive(std::vector<T> &result, const geometry::box<T> &S) const {
                if (this->bounds.overlaps(S))
                    for (const auto &child: this->children)
                        child->search_recursive(result, S);
            }

            /**
             * Function finds the best suiting node from the children.
             * @param entry data to be inserted
             * @return pointer to the leaf node to which the data can be inserted
             */
            virtual void insert(const T &entry) {
                double min = std::numeric_limits<double>::infinity();
                std::shared_ptr<node> best = nullptr;
                // choosing node with the bounding box that will expand the least after insertion
                for (const auto &child: children) {
                    double val = child->bounds.area_covered_by_expansion(entry);
                    if (val < min) {
                        min = val;
                        best = child;
                    }
                }
                best->insert(entry);
            }

            void add(std::shared_ptr<node> node) {
                children.emplace_back(node);
                // check for overflow of the node
                if (children.size() <= M)
                    return;
                auto new_node = std::shared_ptr<Rtree::node>(A::template divide<Rtree::node>(*this));
                // change parent for all children of the new node
                for (const auto &n: new_node->children)
                    n->parent = new_node;
            }

            virtual node *copy() const { return new node(parent); }

            // TODO add find_leaf (or reuse choose leaf)






        protected:
            struct __attribute__((packed)) header {
                type type;
                size_t children;
                id_t id;
                id_t parent;
            };

        private:
            std::vector<id_t> children;
        };

        class leaf : public node {
        public:

            leaf(id_t id, std::shared_ptr<node> parent = nullptr) : node(id, parent) {
            }

            /**
             * Function finds entries that belong to the search area and adds them to result.
             * @param result vector containing entries that were found in the search area
             * @param S bonding box defining area to be searched
             */
            void search_recursive(std::vector<T> &result, const geometry::box<T> &S) const override {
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
            void insert(const T &entry) override {
                entries.push_back(entry);
                if (entries.size() <= M)
                    return;
                // get vector of boxes

                auto new_node = std::shared_ptr<Rtree::node>(A::template divide<node>(*this));
                this->parent->add(new_node);
            }

            virtual node *copy() const { return new leaf(this->parent); }

        private:
            std::vector<geometry::box<T>> entries;
        };

        struct __attribute__((packed)) header {
            const size_t N;
            const size_t PAGE_SIZE;
            id_t root;
            id_t size;
        };

        header tree_h;
        std::experimental::filesystem::path dest;
        std::fstream file;
        std::size_t cache_max;
        std::unordered_map<id_t, std::shared_ptr<node>> cache;
        std::list<id_t> queue;



        void open_file(std::experimental::filesystem::path path) {
            file.open(path);
            if (!file.is_open())
                throw std::invalid_argument("cannot open file at " + path.string());
        }

        std::shared_ptr<node> getNode(id_t id) {
            //if such an element exist inside, simply return it and move the id to the back of the queue
            if(cache.find(id) != cache.end()) {
                queue.remove(id);
                queue.push_back(id);
                return cache.at(id);
            }
            //the node is not loaded, therefore we need to load it
            //if there is no space in the cache, remove the one not accessed for the longest
            if(cache.size() == cache_max){
                cache.erase(queue.front());
                queue.pop_front();
            }
            //load the wanted node and save it to the cache
            std::shared_ptr<node> inserted = getNodeFile(id);
            queue.push_back(id);
            cache[id] = inserted;
            return inserted;
        }

    };
}

#endif //R_TREE_R_TREE_H
