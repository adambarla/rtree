#ifndef R_TREE_NODES_H
#define R_TREE_NODES_H

#include <cstdlib>
#include "geometry.h"

enum type
{
  LEAF,
  NODE,
};

struct __attribute__((packed)) node_h
{
  type t;
  size_t size;
  id_t id;
  id_t parent;
};

class node
{
public:
  node(id_t id, id_t parent = 0) : header({NODE, 0, id, parent}) {}
  node_h header;
  geometry::box bounds;

  /**
     * Function finds entries that belong to the search area and adds them to result.
     * @param result vector containing entries that were found in the search area
     * @param S bonding box defining area to be searched
     */
  virtual void add_points(std::vector<geometry::point> &result, const geometry::box &S) const
  {
  }
  const std::vector<id_t>& get_children() const
  {
    return children;
  }
  virtual void insert(const geometry::point & p)
  {
  }
  virtual size_t size() const
  {
    return children.size();
  }
  virtual void load(node_h h, std::fstream &s)
  {
    header = h;
    id_t tmp;
    children.clear();
    load_common(s);
    for (size_t i = 0; i < header.size; ++i)
    {
      s.read((char *) (&tmp), sizeof(tmp));
      children.push_back(tmp);
    }
  }
  virtual void save(std::fstream &s) const
  {
    save_common(s);
    for (size_t i = 0; i < header.size; ++i)
    {
      id_t tmp = children[i];
      s.write((char *) (&tmp), sizeof(tmp));
    }
  }
protected:
  void load_common(std::fstream &s)
  {
    bounds.load(s);
  }
  void save_common(std::fstream &s) const
  {
    s.write((char *) (&header), sizeof(header));
    bounds.save(s);
  }
private:
  std::vector<id_t> children;
};

class leaf : public node
{
public:
  leaf(id_t id, id_t parent = 0) : node(id, parent) { header.t = LEAF; }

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
  void insert(const geometry::point & p) override
  {
    points.emplace_back(p);
  }
  size_t size() const override
  {
    return points.size();
  }
  void load(node_h h, std::fstream &s) override
  {
    this->header = h;
    this->points.clear();
    load_common(s);
    for (size_t i = 0; i < this->header.size; ++i)
    {
      geometry::point p;
      p.load(s);
      points.push_back(p);
    }
  }
  void save(std::fstream &s) const override
  {
    save_common(s);
    for (size_t i = 0; i < header.size; ++i)
      points[i].save(s);
  }
private:
  std::vector<geometry::point> points;
};

#endif //R_TREE_NODES_H
