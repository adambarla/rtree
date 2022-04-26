#include "dao.h"
#include "r_tree.h"

rtree_dao::rtree_dao(const std::experimental::filesystem::path &path, tree_h h) : header(h)
{
  open_file(path);
}

rtree_dao::~rtree_dao()
{
  write_tree();
  file.close();
}

void rtree_dao::load_tree()
{
  file.seekg(0,std::fstream::beg);
  file.read(reinterpret_cast<char *> (&header), sizeof(tree_h));
  if (!file.good())
    throw std::runtime_error("failed to read rtree");
}

void rtree_dao::write_tree()
{
  assert(file.is_open());
  file.seekp(0,std::fstream::beg);
  file.write(reinterpret_cast<char *> (&header), sizeof(tree_h));
  for (auto &n: cache)
    save_node(n.second);
}

void rtree_dao::open_file(std::experimental::filesystem::path path)
{
  file.open(path, std::ios::binary | std::ios::in | std::ios::out);
  if (!file.is_open())
    file.open(path, std::ios::binary | std::ios::in | std::ios::out | std::ios::trunc);
  if (!file.is_open())
    throw std::invalid_argument("cannot open file at " + path.string());
}

void rtree_dao::seek_write(size_t id)
{
  file.seekp(sizeof(tree_h) + id * header.PAGE_SIZE, std::fstream::beg);
}

void rtree_dao::seek_read(size_t id)
{
    // 40 + 2 * 512
  file.seekg(sizeof(tree_h) + id * header.PAGE_SIZE, std::fstream::beg);
}

std::shared_ptr<node> rtree_dao::read_node(size_t id)
{
  if (!file.is_open())
    throw std::runtime_error("failed to read node");

  seek_read(id);
  node::node_h node_header{};
  file.read((char *) (&node_header), sizeof(node_header));
  std::shared_ptr<node> n;
  //n = node_header.t == node::type::INNER ? std::make_shared<inner_node>(id) :std::make_shared<leaf_node>(id);
  if(node_header.t == node::type::INNER)
      n = std::make_shared<inner_node>(id);
  else
      n = std::make_shared<leaf_node>(id);



  n->load(node_header, file, header.N);
  return n;
}

void rtree_dao::save_node(const std::shared_ptr<node> &n)
{
  if (!file.is_open())
    throw std::runtime_error("failed to save node");

  seek_write(n->header.id);
  n->save(file);
}

std::shared_ptr<node> rtree_dao::get_node(size_t id)
{
  //if such an element exist inside, simply return it and move the id to the back of the queue
  if (cache.find(id) != cache.end())
    return cache.at(id);

  //the node is not loaded, therefore we need to load it
  //if there is no space in the cache, remove the one not accessed for the longest
  if (cache.size() >= cache_max)
  {
    save_node(cache[queue.front()]);
    cache.erase(queue.front());
    queue.pop();
  }
  //load the wanted node and save it to the cache
  queue.push(id);
  return cache[id] = read_node(id);
}

size_t rtree_dao::add_node(std::shared_ptr<node> node)
{
  node->header.id = header.size++;
  if (cache.find(node->header.id) != cache.end())
    cache[node->header.id] = node;
  else
  {
    //insertnem do cache
    if (cache.size() >= cache_max)
    {
      save_node(cache[queue.front()]);
      cache.erase(queue.front());
      queue.pop();
    }
    queue.push(node->header.id);
    cache[node->header.id] = node;
  }
  return node->header.id;
}