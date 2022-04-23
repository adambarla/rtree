#ifndef R_TREE_NODES_H
#define R_TREE_NODES_H

#include <cstdlib>
#include "box.h"
#include "dao.h"
#include "algorithm.h"

class node
{
public:
  enum type
  {
    LEAF,
    INNER,
    NONE
  };

  struct __attribute__((packed)) node_h
  {
    type t;
    size_t size;
    size_t id;
  };

  node(size_t id, type t = NONE) : header({t, 0, id}) {}

  node_h header;
  geometry::box bounds;

  virtual void add_points(std::vector<geometry::point> &result, const geometry::box &S) const = 0;
  virtual void insert(const geometry::point &p)
  {
    ++header.size;
  }
  virtual void load(node_h h, std::fstream &s)
  {
    bounds.load(s);
  }
  virtual void save(std::fstream &s) const
  {
    s.write((char *) (&header), sizeof(header));
    bounds.save(s);
  }
  virtual size_t maximum_size(size_t PAGE_SIZE) const
  {
    return (PAGE_SIZE - sizeof(node_h) - bounds.size_in_file()) / sizeof(size_t);
  }
  virtual size_t size() const
  {
    return children.size();
  }
  const std::vector<size_t> &get_children() const
  {
    return children;
  }

  geometry::box get_box() const
  {
    return bounds;
  }

  virtual std::shared_ptr<node> divide(std::shared_ptr<rtree_dao> dao, size_t min_size) = 0;

protected:
  std::vector<size_t> children;

};

class inner_node : public node
{
public:

  inner_node(size_t id = 0) : node(id, INNER) {}

  void add_points(std::vector<geometry::point> &result, const geometry::box &S) const override {}
  void insert(const geometry::point &p) override {}

  void load(node_h h, std::fstream &s) override
  {
    header = h;
    size_t tmp;
    children.clear();
    node::load(h, s);
    for (size_t i = 0; i < header.size; ++i)
    {
      s.read((char *) (&tmp), sizeof(tmp));
      children.push_back(tmp);
    }
  }
  void save(std::fstream &s) const override
  {
    node::save(s);
    for (size_t i = 0; i < header.size; ++i)
    {
      size_t tmp = children[i];
      s.write((char *) (&tmp), sizeof(tmp));
    }
  }
  void add_child(size_t child)
  {
    children.push_back(child);
  }
  std::shared_ptr<node> divide(std::shared_ptr<rtree_dao> dao, size_t min_size) override
  {
    std::vector<std::shared_ptr<node>> nodes, split1, split2;
    for (size_t id: children)
      nodes.emplace_back(dao->get_node(id));
    std::tie(split1, split2) = algorithm::quadratic::divide<std::shared_ptr<node>>(nodes, min_size);

    fill(split1);

    auto *new_node = new inner_node(header.id);
    new_node->fill(split2);
    return std::shared_ptr<node>((node*)new_node);
  }
private:
  void fill(const std::vector<std::shared_ptr<node>> & v)
  {
    children.clear();
    for(const auto & n : v)
      children.push_back(n->header.id);
    header.size = children.size();
  }
};

class leaf_node : public node
{
public:
  leaf_node(size_t id = 0) : node(id, LEAF) {}

  std::shared_ptr<node> copy() const override
  {
    return std::shared_ptr<node>((node *) new leaf_node(header.id));
  }

  void add_points(std::vector<geometry::point> &result, const geometry::box &S) const override
  {
    if (this->bounds.overlaps(S))
      for (auto const &p: points)
        if (S.contains(p))
          result.push_back(p);
  }
  void insert(const geometry::point &p) override
  {
    points.emplace_back(p);
  }
  size_t size() const override
  {
    return points.size();
  }
  size_t maximum_size(size_t PAGE_SIZE) const override
  {
    assert(points.empty());
    return (PAGE_SIZE - sizeof(node_h) - bounds.size_in_file()) / points[0].size_in_file();
  }
  void load(node_h h, std::fstream &s) override
  {
    this->header = h;
    this->points.clear();
    node::load(h, s);
    for (size_t i = 0; i < this->header.size; ++i)
    {
      geometry::point p;
      p.load(s);
      points.push_back(p);
    }
  }
  void save(std::fstream &s) const override
  {
    node::save(s);
    for (size_t i = 0; i < header.size; ++i)
      points[i].save(s);
  }
private:
  std::vector<geometry::point> points;
};

#endif //R_TREE_NODES_H
