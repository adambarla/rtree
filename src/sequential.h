//
// Created by koledjoz on 23.4.2022.
//

#ifndef BI_VWM_SEQUENTIAL_H
#define BI_VWM_SEQUENTIAL_H
#include <cstdlib>
#include <fstream>
#include <algorithm>
#include <experimental/filesystem>
#include "geometry.h"


struct entry{
    size_t id;
    geometry::point point;

    entry(size_t id, geometry::point point) : id(id), point(point){};

};



class database{
    size_t dimension;
    size_t size;
    std::fstream file;

public:
    database(size_t d, std::experimental::filesystem::path path = "./database.bin");

    database(std::experimental::filesystem::path path = "./database.bin");

    void open_file(std::experimental::filesystem::path path = "./database.bin");

    void insert(geometry::point toInsert);

    std::vector<geometry::point> searchRange(geometry::box box);

    std::vector<geometry::point> nearestNeighbour(geometry::point point, size_t k);

    void save(entry& e);

    entry load(size_t id);

};

#endif //BI_VWM_SEQUENTIAL_H
