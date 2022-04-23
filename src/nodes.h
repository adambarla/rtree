#ifndef R_TREE_NODES_H
#define R_TREE_NODES_H

#include <cstdlib>
#include "geometry.h"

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
    id_t id;
  };

  node(id_t id, type t = NONE) : header({t, 0, id}) {}

  node_h header;
  geometry::box bounds;

  virtual std::shared_ptr<node> copy() const = 0;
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
    return (PAGE_SIZE - sizeof(node_h) - bounds.size_in_file()) / sizeof(id_t);
  }
  virtual size_t size() const { return children.size(); }
  const std::vector<id_t> &get_children() const { return children; }

protected:
  std::vector<id_t> children;
};

class inner_node : public node
{
public:

  inner_node(id_t id = 0) : node(id, INNER) {}

  std::shared_ptr<node> copy() const override
  {
    return std::shared_ptr<node>((node *) new inner_node(header.id));
  }
  void add_points(std::vector<geometry::point> &result, const geometry::box &S) const override {}
  void insert(const geometry::point &p) override {}

  void load(node_h h, std::fstream &s) override
  {
    header = h;
    id_t tmp;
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
      id_t tmp = children[i];
      s.write((char *) (&tmp), sizeof(tmp));
    }
  }
  void add_child(id_t child)
  {
    children.push_back(child);
  }
};

class leaf_node : public node
{
public:
  leaf_node(id_t id = 0) : node(id, LEAF) {}

  std::shared_ptr<node> copy() const override
  {
    return std::shared_ptr<node>((node *) new leaf_node(header.id));
  }

  /**
    * Function finds entries that belong to the search area and adds them to result.
    * @param result vector containing entries that were found in the search area
    * @param S bonding box defining area to be searched
    */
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
  size_t size() const override { return points.size(); }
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
