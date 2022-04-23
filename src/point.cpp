//
// Created by koledjoz on 23.4.2022.
//
#include "point.h"
#include "box.h"


geometry::box geometry::point::get_box() {
    return geometry::box(*this);


}



