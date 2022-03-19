#ifndef R_TREE_R_TREE_H
#define R_TREE_R_TREE_H

#include <stdlib.h>
#include<experimental/filesystem>

class r_tree
{
public:
  r_tree(std::experimental::filesystem::path path = "./");
};

#endif //R_TREE_R_TREE_H
