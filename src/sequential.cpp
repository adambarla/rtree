//
// Created by koledjoz on 23.4.2022.
//





#include "sequential.h"

database::database(size_t d, std::experimental::filesystem::path path) : dimension(d), size(0) {
    open_file(path);
    file.write((char *) (&dimension), sizeof(dimension));
    file.write((char *) (&size), sizeof(size));
    if (!file.good())
        throw std::runtime_error("failed to create rtree");
}



database::database(std::experimental::filesystem::path path) {
    open_file(path);
    file.read((char *) (&dimension), sizeof(dimension));
    file.read((char *) (&size), sizeof(size));
    if (!file.good())
        throw std::runtime_error("failed to read rtree");
}

void database::open_file(std::experimental::filesystem::path path) {
    file.open(path);
    if (!file.is_open())
        throw std::invalid_argument("cannot open file at " + path.string());
}

void database::save(entry &e) {
    size_t pointSize = e.point.size_in_file();
    size_t position = 2* sizeof(size_t) + e.id*pointSize;

    file.seekg(std::fstream::beg + position);
    e.point.save(file);
}


entry database::load(size_t id) {
    geometry::point newPoint(dimension);
    entry newEntry(id, newPoint);
    size_t pointSize = newPoint.size_in_file();
    size_t position = 2* sizeof(size_t) + id*pointSize;

    file.seekg(std::fstream::beg + position);
    newEntry.point.load(file);
    return newEntry;
}

void database::insert(geometry::point toInsert) {
    size_t newID = size++;
    entry newEntry(newID, toInsert);
    save(newEntry);
}

std::vector<geometry::point> database::searchRange(geometry::box box){
    std::vector<geometry::point> output;
    for(int i = 0; i < size; i++){
        entry tmp = load(i);
        if(box.contains(tmp.point))
            output.push_back(tmp.point);
    }
    return output;
}


std::vector<geometry::point> database::nearestNeighbour(geometry::point point, size_t k) {
    std::vector<geometry::point> output;
    std::vector<std::pair<double, size_t>> helper;
    for(int i = 0; i < size; i++){
        entry tmp = load(i);
        helper.emplace_back(point.get_distance(tmp.point), i);
        if(helper.size()*(sizeof(double) + sizeof(size_t)) > 10000000){
            std::sort(helper.begin(), helper.end());
            helper.erase(helper.begin()+k, helper.end());
        }
    }
    std::sort(helper.begin(), helper.end());
    for(int i = 0; i < k; i++){
        entry added = load(helper[i].second);
        output.push_back(added.point);
    }
    return output;
}








