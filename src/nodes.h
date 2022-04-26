#ifndef R_TREE_NODES_H
#define R_TREE_NODES_H

#include <cstdlib>
#include <iostream>
#include "box.h"
#include "dao.h"
#include "algorithm.h"

class node {
public:
    enum type {
        LEAF,
        INNER,
        NONE
    };

    struct __attribute__((packed)) node_h {
        type t;
        size_t size;
        size_t id;
    };

    node(size_t id, type t = NONE) : header({t, 0, id}), bounds() {}

    node_h header;
    geometry::box bounds;

    virtual void add_points(std::vector<geometry::point> &result, const geometry::box &S) const = 0;

    virtual void insert(const geometry::point &p) = 0;

    virtual void load(node_h h, std::fstream &s, size_t dimension) {
        bounds.load(s, dimension);
    }

    virtual void save(std::fstream &s) const {
        s.write(reinterpret_cast<const char *> (&header), sizeof(header));
        bounds.save(s);
    }

    virtual size_t maximum_size(size_t PAGE_SIZE, size_t dimenstion) const {
        return (PAGE_SIZE - sizeof(node_h) - geometry::box::size_in_file(dimenstion)) / sizeof(size_t);
    }

    virtual size_t size() const {
        return children.size();
    }

    const std::vector<size_t> &get_children() const {
        return children;
    }

    geometry::box get_box() const {
        return bounds;
    }

    virtual std::shared_ptr<node> divide(std::shared_ptr<rtree_dao> dao, size_t min_size) = 0;

    virtual std::optional<geometry::point> get_near(const geometry::point &wanted) {
        return {};
    }

protected:
    std::vector<size_t> children;
};

class inner_node : public node {
public:

    inner_node(size_t id = 0) : node(id, INNER) {}

    void add_points(std::vector<geometry::point> &result, const geometry::box &S) const override {
    }

    void insert(const geometry::point &p) override {}

    void load(node_h h, std::fstream &s, size_t dimension) override {
        header = h;
        size_t tmp;
        children.clear();
        node::load(h, s, dimension);
        for (size_t i = 0; i < header.size; ++i) {
            s.read(reinterpret_cast<char *> (&tmp), sizeof(tmp));
            children.push_back(tmp);
        }
    }

    void save(std::fstream &s) const override {
        node::save(s);
        for (size_t i = 0; i < header.size; ++i) {
            size_t tmp = children[i];
            s.write(reinterpret_cast<char *> (&tmp), sizeof(tmp));
        }
    }

    void add_child(std::shared_ptr<node> child) {
        header.size++;
        children.push_back(child->header.id);
        bounds.expand(child->bounds);
    }

    std::shared_ptr<node> divide(std::shared_ptr<rtree_dao> dao, size_t min_size) override {
        std::vector<std::shared_ptr<node>> nodes, split1, split2;
        for (size_t id: children)
            nodes.emplace_back(dao->get_node(id));

        std::shared_ptr<inner_node>new_node = std::make_shared<inner_node>(inner_node(header.id));
        std::tie(split1, bounds, split2, new_node->bounds) = algorithm::quadratic::divide<std::shared_ptr<node>>(nodes,
                                                                                                                 min_size);

        fill(split1);
        new_node->fill(split2);
        return new_node;
    }

private:
    void fill(const std::vector<std::shared_ptr<node>> &v) {
        children.clear();
        for (const auto &n: v)
            children.push_back(n->header.id);
        header.size = children.size();
    }
};

class leaf_node : public node {
public:
    leaf_node(size_t id = 0) : node(id, LEAF) {}

    void add_points(std::vector<geometry::point> &result, const geometry::box &S) const override {
        if (this->header.size == 0)
            return;
        if (this->bounds.overlaps(S))
            for (auto const &p: points)
                if (S.contains(*p))
                    result.push_back(*p);
    }

    std::optional<geometry::point> get_near(const geometry::point &wanted) override {
        if (size() == 0)
            return {};
        double min = std::numeric_limits<double>::infinity();
        std::optional<geometry::point> out;
        for (auto const &x: points) {
            double dist = x->get_distance(wanted);
            if (dist != 0 && dist < min) {
                out = *x;
            }
        }
        return out;
    }

    std::shared_ptr<node> divide(std::shared_ptr<rtree_dao> dao, size_t min_size) override {
        std::vector<std::shared_ptr<geometry::point>> split1, split2;
        std::shared_ptr<leaf_node>new_node = std::make_shared<leaf_node>(leaf_node(header.id));

        std::tie(split1, bounds, split2, new_node->bounds) =
                algorithm::quadratic::divide<std::shared_ptr<geometry::point>>(points, min_size);

        points = split1;
        header.size = split1.size();

        new_node->points = split2;
        new_node->header.size = split2.size();

        return new_node;
    }

    void insert(const geometry::point &p) override {
        ++header.size;
        points.emplace_back(std::make_shared<geometry::point>(p));
        this->bounds.expand(p.get_box());
    }

    size_t size() const override {
        return points.size();
    }

    size_t maximum_size(size_t PAGE_SIZE, size_t dimension) const override {
        return (PAGE_SIZE - sizeof(node_h) - geometry::box::size_in_file(dimension)) /
               geometry::point::size_in_file(dimension);
    }

    void load(node_h h, std::fstream &s, size_t dimension) override {
        this->header = h;
        this->points.clear();
        node::load(h, s, dimension);
        for (size_t i = 0; i < this->header.size; ++i) {
            geometry::point p(0);
            p.load(s, dimension);
            points.emplace_back(std::make_shared<geometry::point>(p));
        }
    }

    void save(std::fstream &s) const override {
        node::save(s);
        for (size_t i = 0; i < header.size; ++i)
            points[i]->save(s);
    }

private:
    std::vector<std::shared_ptr<geometry::point>> points;
};

#endif //R_TREE_NODES_H
