// WAREHOUSE_ROBOT_COORDINATION_SYSTEM.cpp
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <iomanip>
#include <ctime>
#include <cstdlib>
#include <limits>
#include <algorithm>
#include <chrono>
#include <thread>
#include <windows.h>
#include "warehouse_config.h"

using namespace std;

// ======================
// Data Structures
// ======================
struct InventoryItem {
    string id;
    string name;
    int quantity;
    pair<int, int> location;
};

struct Order {
    string order_id;
    string customer;
    vector<pair<string, int>> items;
    string status;
    string timestamp;
};

struct Robot {
    int x = LOADING_STATION.first;
    int y = LOADING_STATION.second;
    bool carrying_item = false;
    string current_item;
    int current_quantity = 0;
    string current_order;
};

// ======================
// Global Variables
// ======================
Robot robot;
vector<InventoryItem> inventory;
vector<Order> orders;

// ======================
// Cross-Platform Setup
// ======================
#ifdef _WIN32
    #define CLEAR_SCREEN "cls"
    #define SLEEP(x) Sleep(x)
#else
    #define CLEAR_SCREEN "clear"
    #define SLEEP(x) usleep(x * 1000)
#endif

// ======================
// Function Declarations
// ======================
void initializeSystem();
void processOrders();
void displayWarehouse();
bool moveRobot(int target_x, int target_y);
void fulfillOrder(Order& order);
bool pickItem(const string& item_name, int quantity, const pair<int, int>& location);
void returnToStation();
void loadInventory();
void saveInventory();
void loadOrders();
void updateOrderStatus(const Order& order);
string getCurrentTimestamp();
void logAction(const string& message, bool show_time = true);
void displayMainMenu();
void clearScreen();
void displayInventory();
void displayPendingOrders();

// ======================
// Main Function
// ======================
int main() {
    initializeSystem();
    int choice;
    
    do {
        displayMainMenu();
        cout << "Enter your choice: ";
        cin >> choice;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch(choice) {
            case 1:
                clearScreen();
                processOrders();
                break;
            case 2:
                clearScreen();
                displayWarehouse();
                break;
            case 3:
                clearScreen();
                displayInventory();
                break;
            case 4:
                clearScreen();
                displayPendingOrders();
                break;
            case 5:
                cout << "Exiting system...\n";
                break;
            default:
                cout << "Invalid choice. Please try again.\n";
        }
    } while(choice != 5);

    saveInventory();
    return 0;
}

// ======================
// Core Functions
// ======================
void initializeSystem() {
    clearScreen();
    cout << "=== Warehouse Robot System Initialization ===\n";
    loadInventory();
    loadOrders();
    logAction("System initialized. " + to_string(inventory.size()) + 
             " items in inventory, " + to_string(orders.size()) + " orders loaded.");
}

void processOrders() {
    if (orders.empty()) {
        cout << "No orders to process.\n";
        return;
    }

    int processed_count = 0;
    for (auto& order : orders) {
        if (order.status == "Pending") {
            clearScreen();
            cout << "Processing Order: " << order.order_id << " for " << order.customer << "\n";
            robot.current_order = order.order_id;
            fulfillOrder(order);
            processed_count++;
        }
    }
    logAction("Processed " + to_string(processed_count) + " orders.");
}

void displayWarehouse() {
    cout << "\nWarehouse Layout (Y-axis is rows, X-axis is columns):\n";
    cout << " 0 1 2 3 4 (X)\n";
    cout << " +-----------------------+\n";
    
    for (int y = WAREHOUSE_HEIGHT-1; y >= 0; y--) {
        cout << y << " |";
        for (int x = 0; x < WAREHOUSE_WIDTH; x++) {
            if (x == robot.x && y == robot.y) {
                cout << " R ";
            }
            else if (x == LOADING_STATION.first && y == LOADING_STATION.second) {
                cout << " L ";
            }
            else if (find(SHELVES.begin(), SHELVES.end(), make_pair(x,y)) != SHELVES.end()) {
                cout << " S ";
            }
            else {
                cout << "   ";
            }
            cout << "|";
        }
        cout << "\n +-----------------------+\n";
    }
    
    cout << " (Y) \n";
    cout << "Key: R=Robot, S=Shelf, L=Loading Station\n";
    cout << "Robot is " << (robot.carrying_item ? "carrying " + 
                          robot.current_item : "not carrying items") << "\n";
}

bool moveRobot(int target_x, int target_y) {
    if (target_x < 0 || target_x >= WAREHOUSE_WIDTH || 
        target_y < 0 || target_y >= WAREHOUSE_HEIGHT) {
        logAction("Error: Invalid target location (" + to_string(target_x) + 
                 "," + to_string(target_y) + ")");
        return false;
    }

    logAction("Moving to (" + to_string(target_x) + "," + to_string(target_y) + ")", false);
    
    auto moveStep = [&](int& current, int target, bool is_x_axis) {
        while (current != target) {
            if (current < target) current++;
            else current--;
            clearScreen();
            cout << "Robot Movement in Progress...\n";
            displayWarehouse();
            Sleep(300);
        }
    };

    moveStep(robot.y, target_y, false);
    moveStep(robot.x, target_x, true);
    return true;
}

void fulfillOrder(Order& order) {
    bool order_complete = true;
    
    for (auto& item : order.items) {
        auto it = find_if(inventory.begin(), inventory.end(),
            [&item](const InventoryItem& inv_item) {
                return (inv_item.name == item.first) && (inv_item.quantity >= item.second);
            });

        if (it == inventory.end()) {
            logAction(" Out of stock: " + item.first, false);
            order_complete = false;
            continue;
        }

        if (!pickItem(item.first, item.second, it->location)) {
            order_complete = false;
        }
    }

    order.status = order_complete ? "Completed" : "Partially Fulfilled";
    updateOrderStatus(order);
    logAction("Finished order " + order.order_id + " - Status: " + order.status, false);
}

bool pickItem(const string& item_name, int quantity, const pair<int, int>& location) {
    if (!moveRobot(location.first, location.second)) {
        return false;
    }

    logAction(" Picking " + to_string(quantity) + " " + item_name, false);
    robot.carrying_item = true;
    robot.current_item = item_name;
    robot.current_quantity = quantity;

    auto it = find_if(inventory.begin(), inventory.end(),
        [&item_name](const InventoryItem& item) {
            return item.name == item_name;
        });

    if (it != inventory.end()) {
        it->quantity -= quantity;
        if (it->quantity <= 0) {
            inventory.erase(it);
        }
    }

    Sleep(300);
    returnToStation();
    return true;
}

void returnToStation() {
    if (moveRobot(LOADING_STATION.first, LOADING_STATION.second)) {
        logAction(" Delivered " + to_string(robot.current_quantity) + " " + 
                 robot.current_item, false);
        robot.carrying_item = false;
        Sleep(300);
    }
}

// ======================
// File I/O Operations
// ======================
void loadInventory() {
    ifstream inv_file("inventory.csv");
    inventory.clear();

    if (!inv_file) {
        logAction("Warning: Inventory file not found");
        return;
    }

    string line, temp;
    getline(inv_file, line); // Skip header

    while (getline(inv_file, line)) {
        stringstream ss(line);
        InventoryItem item;

        try {
            getline(ss, item.id, ',');
            getline(ss, item.name, ',');
            
            getline(ss, temp, ',');
            item.quantity = stoi(temp);
            
            getline(ss, temp, ',');
            int x = stoi(temp);
            
            getline(ss, temp, ',');
            int y = stoi(temp);
            
            item.location = {x, y};

            if (find(SHELVES.begin(), SHELVES.end(), item.location) == SHELVES.end()) {
                logAction("Warning: Invalid shelf location (" + to_string(x) + 
                         "," + to_string(y) + ") for item " + item.id);
                continue;
            }

            inventory.push_back(item);
        }
        catch (...) {
            logAction("Error parsing inventory line: " + line);
        }
    }
}

void saveInventory() {
    ofstream inv_file("inventory.csv");
    if (!inv_file) {
        logAction("Error: Could not save inventory file");
        return;
    }

    inv_file << "ID,Name,Quantity,X,Y\n";
    for (const auto& item : inventory) {
        inv_file << item.id << ","
                << item.name << ","
                << item.quantity << ","
                << item.location.first << ","
                << item.location.second << "\n";
    }
    logAction("Inventory saved successfully");
}

void loadOrders() {
    ifstream orders_file("orders.csv");
    orders.clear();

    // If file doesn't exist, create a new one with a header
    if (!orders_file) {
        cerr << "Warning: Orders file not found. Creating new one.\n";
        ofstream new_file("orders.csv");
        new_file << "OrderID;Customer;Items;Status;Timestamp\n";
        new_file.close();
        return;
    }

    string line;
    // getline(orders_file, line); // Skip header

    while (getline(orders_file, line)) {
        stringstream ss(line);
        Order order;
        string items_str;

        try {
            getline(ss, order.order_id, ';');
            getline(ss, order.customer, ';');
            getline(ss, items_str, ';');
            getline(ss, order.status, ';');
            getline(ss, order.timestamp, ';');

            // Parse items (format: ItemName:Quantity)
            stringstream items_ss(items_str);
            string item_str;
            while (getline(items_ss, item_str, ',')) {
                stringstream item_ss(item_str);
                string name;
                string qty_str;
                getline(item_ss, name, ':');
                getline(item_ss, qty_str);

                int quantity = stoi(qty_str);
                order.items.push_back({name, quantity});
            }

            orders.push_back(order);
        } catch (...) {
            cerr << "Error parsing order line: " << line << "\n";
        }
    }
}


void updateOrderStatus(const Order& order) {
    vector<string> lines;
    string line;
    
    ifstream in_file("orders.csv");
    while (getline(in_file, line)) {
        if (!line.empty() && line.find(order.order_id) != 0) {
            lines.push_back(line);
        }
    }
    in_file.close();

    ofstream out_file("orders.csv");
    out_file << "OrderID;Customer;Items;Status;Timestamp\n";
    for (const auto& ln : lines) {
        out_file << ln << "\n";
    }
    
    out_file << order.order_id << ";"
            << order.customer << ";";
    
    for (size_t i = 0; i < order.items.size(); i++) {
        out_file << order.items[i].first << ":" << order.items[i].second;
        if (i < order.items.size() - 1) out_file << ",";
    }
    
    out_file << ";" << order.status << ";"
            << (order.status == "Pending" ? order.timestamp : getCurrentTimestamp()) 
            << "\n";
}

// ======================
// Utility Functions
// ======================
string getCurrentTimestamp() {
    auto now = chrono::system_clock::now();
    time_t now_time = chrono::system_clock::to_time_t(now);
    tm tm = *localtime(&now_time);
    char buffer[80];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &tm);
    return string(buffer);
}

void logAction(const string& message, bool show_time) {
    ofstream log_file("robot_actions.log", ios::app);
    string entry = show_time ? "[" + getCurrentTimestamp() + "] " + message : message;
    
    if (log_file) {
        log_file << entry << "\n";
    }
    cout << entry << endl;
}

void displayMainMenu() {
    cout << "\n===== Warehouse Robot Control =====" << endl;
    cout << "1. Process All Pending Orders" << endl;
    cout << "2. View Warehouse Map" << endl;
    cout << "3. View Current Inventory" << endl;
    cout << "4. View Pending Orders" << endl;
    cout << "5. Exit System" << endl;
    cout << "=================================" << endl;
}

void clearScreen() {
    system(CLEAR_SCREEN);
}

void displayInventory() {
    cout << "\n=== Current Inventory ===\n";
    cout << "ID         Name            Qty  Location\n";
    cout << "----------------------------------------\n";
    
    for (const auto& item : inventory) {
        cout << left << setw(10) << item.id
             << setw(16) << item.name
             << setw(5) << item.quantity
             << "(" << item.location.first << "," 
             << item.location.second << ")\n";
    }
    
    cout << "----------------------------------------\n";
    cout << "Total items: " << inventory.size() << "\n";
}

void displayPendingOrders() {
    cout << "\n=== Pending Orders ===\n";
    vector<Order> pending_orders;
    
    for (const auto& order : orders) {
        if (order.status == "Pending") {
            pending_orders.push_back(order);
        }
    }

    if (pending_orders.empty()) {
        cout << "No pending orders.\n";
        return;
    }

    cout << "Order ID   Customer          Items\n";
    cout << "----------------------------------------\n";
    
    for (const auto& order : pending_orders) {
        cout << left << setw(11) << order.order_id
             << setw(18) << order.customer;
        
        for (size_t i = 0; i < order.items.size(); i++) {
            cout << order.items[i].first << " x" << order.items[i].second;
            if (i < order.items.size() - 1) cout << ", ";
        }
        cout << "\n";
    }
    
    cout << "----------------------------------------\n";
}
