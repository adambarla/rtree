#ifndef R_TREE_DAO_H
#define R_TREE_DAO_H

#include <cstdlib>
#include <experimental/filesystem>
#include <unordered_map>
#include <memory>
#include <queue>
#include <fstream>

class node;

struct __attribute__((packed)) tree_h
{
  size_t N;
  size_t PAGE_SIZE;
  double FILL;
  size_t root;
  size_t size;
};

class rtree_dao
{
public:
  tree_h header;
  rtree_dao(const std::experimental::filesystem::path& path, tree_h h = {});
  ~rtree_dao();
  void load_tree();
  void write_tree();

  std::shared_ptr<node> read_node(size_t id);
  void save_node(const std::shared_ptr<node> &n);
  std::shared_ptr<node> get_node(size_t id);
  size_t add_node(std::shared_ptr<node> node);

private:
  std::fstream file;
  std::size_t cache_max = 5; // 2000
  std::unordered_map<size_t, std::shared_ptr<node>> cache;
  std::queue<size_t> queue;

  void open_file(std::experimental::filesystem::path path);
  void seek_write(size_t id);
  void seek_read(size_t id);
};

#endif //R_TREE_DAO_H
