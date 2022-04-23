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
  node_h header;
  geometry::box<geometry::point> bounds;
  virtual void add_points(std::vector<geometry::point> &result, const geometry::box<geometry::point> &S) const
  {
  }
  virtual std::vector<id_t> get_children() const
  {
    return children;
  }
  virtual void load(node_h &&h, geometry::box<geometry::point> && b, std::fstream &s, size_t dimension)
  {
    header = std::move(h);
    bounds = std::move(b);
    id_t tmp;
    children.clear();
    for (size_t i = 0; i < header.size; ++i)
    {
      s.read((char *) (&tmp), sizeof(tmp));
      children.push_back(tmp);
    }
  }
protected:
  void save_common(std::fstream &s, size_t dimenstion)
  {
    s.write((char*)(&header),sizeof(header));

    for (size_t i = 0; i < dimenstion; ++i)
    {
      id_t tmp = bounds.[i];
      s.write((char*)(&tmp),sizeof(tmp));
    }
    for (size_t i = 0; i < dimenstion; ++i)
    {
      s.write((char*)(&header),sizeof(header));
      h.push_back(tmp);
    }
  }
private:
  std::vector<id_t> children;
};

class leaf : public node
{
  void add_points(std::vector<geometry::point> &result, const geometry::box<geometry::point> &S) const override
  {
    if (this->bounds.overlaps(S))
      for (auto const &p: points)
        if (S.contains(p))
          result.push_back(p);
  }
  std::vector<id_t> get_children() const override
  {
    return {};
  }
  void load(node_h &&h, geometry::box<geometry::point> && b, std::fstream &s, size_t dimension) override
  {
    this->header = std::move(h);
    this->bounds = std::move(b);

    this->points.clear();
    for (size_t i = 0; i < this->header.size; ++i)
    {
      int tmp;
      std::vector<int> tmp_point;
      for (size_t j = 0; j < dimension; ++j)
      {
        file.read((char *) (&tmp), sizeof(tmp));
        tmp_point.push_back(tmp);
      }
      points.emplace_back(tmp_point);
    }
  }
private:
  std::vector<geometry::point> points;
};

#endif //R_TREE_NODES_H
