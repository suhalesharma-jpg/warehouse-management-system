#pragma once
#include <vector>
#include <utility>

// Warehouse dimensions
const int WAREHOUSE_WIDTH = 5;  // Columns 0-4
const int WAREHOUSE_HEIGHT = 9; // Rows 0-8

// Loading station location
const std::pair<int, int> LOADING_STATION = {2, 1};

// Valid shelf locations in the warehouse
const std::vector<std::pair<int, int>> SHELVES = {
    {1,2}, {2,2}, {3,2}, {4,2},  // Row 2
    {1,4}, {2,4}, {3,4}, {4,4},  // Row 4
    {1,6}, {2,6}, {3,6}, {4,6}   // Row 6
};
