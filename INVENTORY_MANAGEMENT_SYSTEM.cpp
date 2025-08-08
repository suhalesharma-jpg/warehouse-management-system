// INVENTORY_MANAGEMENT_SYSTEM.cpp
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <iomanip>
#include <ctime>
#include <algorithm>
#include <limits>
#include "warehouse_config.h"

using namespace std;

struct Product {
    string id;
    string name;
    int quantity;
    int x;
    int y;
    string expiryDate;
    double price;
};

// Function prototypes
void displayMenu();
void addProduct(vector<Product>& inventory);
void removeProduct(vector<Product>& inventory);
void viewInventory(const vector<Product>& inventory);
void checkExpiredProducts(vector<Product>& inventory);
void saveToCSV(const vector<Product>& inventory);
void loadFromCSV(vector<Product>& inventory);
string timeToString(time_t time);
time_t stringToTime(const string& timeStr);
void displayProduct(const Product& product);
bool compareByLocation(const Product& a, const Product& b);
void searchProduct(const vector<Product>& inventory);
bool validateCoordinates(int x, int y);

int main() {
    vector<Product> inventory;
    loadFromCSV(inventory);
    
    cout << "=== Inventory Management System ===\n";
    cout << "Loaded " << inventory.size() << " products\n";

    int choice;
    do {
        displayMenu();
        cout << "Enter your choice: ";
        cin >> choice;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch(choice) {
            case 1: addProduct(inventory); break;
            case 2: removeProduct(inventory); break;
            case 3: viewInventory(inventory); break;
            case 4: checkExpiredProducts(inventory); break;
            case 5: searchProduct(inventory); break;
            case 6: saveToCSV(inventory); break;
            case 7: cout << "Exiting...\n"; break;
            default: cout << "Invalid choice. Try again.\n";
        }
    } while(choice != 7);

    saveToCSV(inventory);
    return 0;
}

bool validateCoordinates(int x, int y) {
    return find(SHELVES.begin(), SHELVES.end(), make_pair(x,y)) != SHELVES.end();
}

void addProduct(vector<Product>& inventory) {
    Product newProduct;
    cout << "\n=== Add New Product ===\n";

    // Product ID
    cout << "Enter Product ID (e.g., P1001): ";
    getline(cin, newProduct.id);

    // Check for duplicate ID
    for (const auto& p : inventory) {
        if (p.id == newProduct.id) {
            cout << "Error: Product ID already exists!\n";
            return;
        }
    }

    // Product Name
    cout << "Enter Product Name: ";
    getline(cin, newProduct.name);

    // Quantity
    cout << "Enter Quantity: ";
    while (!(cin >> newProduct.quantity) || newProduct.quantity < 0) {
        cout << "Invalid input. Enter positive number: ";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
    cin.ignore();

    // Location validation
    do {
        cout << "Enter X coordinate (1-4): ";
        cin >> newProduct.x;
    } while(newProduct.x < 1 || newProduct.x > 4);

    do {
        cout << "Enter Y coordinate (2/4/6): ";
        cin >> newProduct.y;
    } while(newProduct.y != 2 && newProduct.y != 4 && newProduct.y != 6);
    
    // Expiry Date
    cout << "Enter Expiry Date (YYYY-MM-DD): ";
    getline(cin, newProduct.expiryDate);

    // Price
    cout << "Enter Price: $";
    while (!(cin >> newProduct.price) || newProduct.price <= 0) {
        cout << "Invalid input. Enter positive value: $";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
    cin.ignore();

    inventory.push_back(newProduct);
    cout << "Product added successfully!\n";
}

void removeProduct(vector<Product>& inventory) {
    if (inventory.empty()) {
        cout << "Inventory is empty!\n";
        return;
    }

    cout << "\n=== Remove Product ===\n";
    string id;
    cout << "Enter Product ID to remove: ";
    getline(cin, id);

    int qtyToRemove;
    cout << "Enter quantity to remove (0 to delete completely): ";
    cin >> qtyToRemove;
    cin.ignore();

    bool found = false;
    for (auto it = inventory.begin(); it != inventory.end(); ++it) {
        if (it->id == id) {
            found = true;
            if (qtyToRemove <= 0 || qtyToRemove >= it->quantity) {
                cout << "Removing product " << it->name << " completely.\n";
                inventory.erase(it);
            } else {
                it->quantity -= qtyToRemove;
                cout << "Removed " << qtyToRemove << " units. Remaining: "
                     << it->quantity << "\n";
            }
            break;
        }
    }

    if (!found) {
        cout << "Product not found!\n";
    }
}

void viewInventory(const vector<Product>& inventory) {
    if (inventory.empty()) {
        cout << "Inventory is empty!\n";
        return;
    }

    vector<Product> sortedInventory = inventory;
    sort(sortedInventory.begin(), sortedInventory.end(),
        [](const Product& a, const Product& b) {
            return (a.x == b.x) ? (a.y < b.y) : (a.x < b.x);
        });

    cout << "\n=== Current Inventory ===\n";
    cout << "-----------------------------------------------------------------\n";
    cout << left << setw(10) << "ID" << setw(20) << "Name"
         << setw(8) << "Qty" << setw(8) << "X" << setw(8) << "Y"
         << setw(12) << "Expiry" << setw(8) << "Price" << "\n";
    cout << "-----------------------------------------------------------------\n";
    
    for (const auto& p : sortedInventory) {
        cout << left << setw(10) << p.id
             << setw(20) << p.name
             << setw(8) << p.quantity
             << setw(8) << p.x
             << setw(8) << p.y
             << setw(12) << p.expiryDate
             << "$" << fixed << setprecision(2) << p.price << "\n";
    }
    
    cout << "-----------------------------------------------------------------\n";
    cout << "Total products: " << inventory.size() << "\n";
}

void checkExpiredProducts(vector<Product>& inventory) {
    time_t now = time(nullptr);
    int expiredCount = 0;
    
    cout << "\n=== Checking Expired Products ===\n";
    for (auto it = inventory.begin(); it != inventory.end(); ) {
        time_t expiry = stringToTime(it->expiryDate);
        if (expiry < now) {
            cout << "EXPIRED: " << it->name << " (ID: " << it->id
                 << ", Expired: " << it->expiryDate << ")\n";
            it = inventory.erase(it);
            expiredCount++;
        } else {
            ++it;
        }
    }

    if (expiredCount == 0) {
        cout << "No expired products found.\n";
    } else {
        cout << "Removed " << expiredCount << " expired products.\n";
    }
}

void searchProduct(const vector<Product>& inventory) {
    cout << "\n=== Search Product ===\n";
    string term;
    cout << "Enter product ID or name: ";
    getline(cin, term);

    vector<Product> results;
    for (const auto& p : inventory) {
        if (p.id.find(term) != string::npos || 
            p.name.find(term) != string::npos) {
            results.push_back(p);
        }
    }

    if (results.empty()) {
        cout << "No matching products found.\n";
    } else {
        cout << "Found " << results.size() << " matches:\n";
        for (const auto& p : results) {
            displayProduct(p);
        }
    }
}

void displayProduct(const Product& p) {
    cout << "ID: " << p.id << "\n";
    cout << "Name: " << p.name << "\n";
    cout << "Quantity: " << p.quantity << "\n";
    cout << "Location: (" << p.x << "," << p.y << ")\n";
    cout << "Expiry: " << p.expiryDate << "\n";
    cout << "Price: $" << fixed << setprecision(2) << p.price << "\n";
    cout << "----------------------------\n";
}

void displayMenu() {
    cout << "\n===== Main Menu =====\n";
    cout << "1. Add Product\n";
    cout << "2. Remove Product\n";
    cout << "3. View Inventory\n";
    cout << "4. Check Expired Products\n";
    cout << "5. Search Product\n";
    cout << "6. Save Inventory\n";
    cout << "7. Exit\n";
}

void saveToCSV(const vector<Product>& inventory) {
    ofstream outFile("inventory.csv");
    if (!outFile) {
        cerr << "Error saving inventory file!\n";
        return;
    }

    outFile << "ID,Name,Quantity,X,Y,ExpiryDate,Price\n";
    for (const auto& p : inventory) {
        outFile << p.id << ","
                << p.name << ","
                << p.quantity << ","
                << p.x << ","
                << p.y << ","
                << p.expiryDate << ","
                << p.price << "\n";
    }

    cout << "Inventory saved to 'inventory.csv' (" 
         << inventory.size() << " products)\n";
}

void loadFromCSV(vector<Product>& inventory) {
    ifstream inFile("inventory.csv");
    if (!inFile) {
        cout << "No existing inventory file. Starting fresh.\n";
        return;
    }

    string header;
    getline(inFile, header);

    string line;
    while (getline(inFile, line)) {
        stringstream ss(line);
        Product p;
        string temp;

        try {
            getline(ss, p.id, ',');
            getline(ss, p.name, ',');
            
            getline(ss, temp, ',');
            p.quantity = stoi(temp);
            
            getline(ss, temp, ',');
            p.x = stoi(temp);
            
            getline(ss, temp, ',');
            p.y = stoi(temp);
            
            getline(ss, p.expiryDate, ',');
            
            getline(ss, temp, ',');
            p.price = stod(temp);

            if (!validateCoordinates(p.x, p.y)) {
                cerr << "Warning: Invalid coordinates (" << p.x << "," << p.y
                     << ") for item " << p.id << ". Skipping.\n";
                continue;
            }

            inventory.push_back(p);
        }
        catch (...) {
            cerr << "Error parsing line: " << line << "\n";
        }
    }
}

string timeToString(time_t time) {
    tm* tm = localtime(&time);
    char buffer[20];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d", tm);
    return string(buffer);
}

time_t stringToTime(const string& timeStr) {
    tm tm = {0};
    istringstream ss(timeStr);
    char dash;
    ss >> tm.tm_year >> dash >> tm.tm_mon >> dash >> tm.tm_mday;
    tm.tm_year -= 1900;
    tm.tm_mon -= 1;
    return mktime(&tm);
}
