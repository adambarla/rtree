#ifndef R_TREE_R_TREE_H
#define R_TREE_R_TREE_H

#include <cstdlib>
#include <cmath>
#include <memory>
#include <vector>
#include <array>
#include <memory>

#include "nodes.h"
#include "box.h"
#include "point.h"
#include "algorithm.h"
#include "dao.h"

// reference https://dl.acm.org/doi/epdf/10.1145/971697.602266

namespace rtree {
    /**
     * @tparam A class implementing a static function for node splitting
     */
    class Rtree {
    public:

        Rtree(size_t n = 2,
              size_t page_size = 4096,
              double fill = 0,
              std::experimental::filesystem::path path = "./rtree.bin")
                : dao(new rtree_dao(path, {n, page_size, fill, 0, 0})), dest(path) {

        }

        ~Rtree() {
            save_tree();
        }

        void create_tree() {
            dao->add_node(std::make_shared<leaf_node>());
        }

        void load_tree() {
            dao->load_tree();
        }

        void save_tree() {
            dao->write_tree();
        }

        size_t get_dimension(){
            return this->dao->header.N;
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
        std::vector<geometry::point> search(const geometry::box &S) const {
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
        void insert(std::initializer_list<geometry::point> entries) {
            insert(entries.begin(), entries.end());
        }

        template<class It>
        void insert(It first, It last) {
            while (first != last)
                insert(*(first++));
        }

        void insert(const geometry::point &entry) {
            insert_recursive(dao->get_node(dao->header.root), std::shared_ptr<node>(), entry);
        }

        std::optional<geometry::point> find_nearest(const geometry::point &entry) {
            std::vector<geometry::point> returned;
            std::optional<geometry::point> near = get_near_recursive(dao->get_node(dao->header.root), entry);
            double distance;
            if (near.has_value())
                distance = entry.get_distance(near.value());
            else
                distance = 1;
            while (returned.size() < 1) {
                returned = search(entry.area_by_distance(distance));
                distance *= 2;
                if(distance == std::numeric_limits<double>::infinity())
                    return {};
            }
            for (size_t i = 0; i < returned.size(); i++) {
                if (entry.get_distance(returned[i]) == 0) {
                    returned.erase(returned.begin() + i);
                    break;
                }
            }
            size_t best;
            double min = std::numeric_limits<double>::infinity();
            for (size_t j = 0; j < returned.size(); j++) {
                double distance = entry.get_distance(returned[j]);
                if (distance < min) {
                    min = distance;
                    best = j;
                }
            }
            if(returned.empty())
                return {};
            return returned[best];
        }

        // TODO add deletion

    private:
        std::shared_ptr<rtree_dao> dao;
        std::experimental::filesystem::path dest;

        std::optional<geometry::point> get_near_recursive(const std::shared_ptr<node> &curr, geometry::point wanted) {
            for (auto const &child: curr->get_children()) {
                std::shared_ptr<node> child_node = dao->get_node(child);
                if (child_node->bounds.contains(wanted))
                    return get_near_recursive(child_node, wanted);
            }
            return curr->get_near(wanted);
        }

        void search_recursive(const std::shared_ptr<node> &curr,
                              std::vector<geometry::point> &result,
                              const geometry::box &S) const {
            curr->add_points(result, S);
            for (auto const &child: curr->get_children()) {
                std::shared_ptr<node> child_node = dao->get_node(child);
                if (child_node->bounds.overlaps(S))
                    search_recursive(child_node, result, S);
            }
        }

        void insert_recursive(const std::shared_ptr<node> &n,
                              const std::shared_ptr<node> &parent,
                              const geometry::point &entry) {
            std::shared_ptr<node> best = choose_child(n->get_children(), entry);
            if (!best)
                n->insert(entry);
            else
                insert_recursive(best, n, entry);

            size_t max_size = n->maximum_size(dao->header.PAGE_SIZE, dao->header.N);
            size_t min_size = max_size * dao->header.FILL / 100.0;
            if (n->size() <= max_size)
                return;

            std::shared_ptr<node> new_node = n->divide(dao, min_size);
            dao->add_node(new_node);

            if (!parent) {
                std::shared_ptr<inner_node> inner = std::make_shared<inner_node>();
                inner->add_child(new_node);
                inner->add_child(n);
                std::shared_ptr<node> new_root(inner);
                dao->header.root = dao->add_node(new_root);
            } else
                ((inner_node *) (parent.get()))->add_child(new_node);
        }

        std::shared_ptr<node> choose_child(const std::vector<size_t> &children,
                                           const geometry::point &entry) {
            std::shared_ptr<node> best_node = nullptr;
            double best_area = std::numeric_limits<double>::infinity();
            for (const auto &child: children) {
                std::shared_ptr<node> child_node = dao->get_node(child);
                double tmp_area = child_node->bounds.area_covered_by_expansion(entry);
                if (best_area > tmp_area
                    || (best_area == tmp_area && best_node->bounds.get_area() > child_node->bounds.get_area())
                    || (best_area == tmp_area && best_node->bounds.get_area() == child_node->bounds.get_area() &&
                        best_node->size() > child_node->size())) {
                    best_area = tmp_area;
                    best_node = child_node;
                }
            }
            return best_node;
        }
    };
}

#endif //R_TREE_R_TREE_H
