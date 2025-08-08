// CUSTOMER_FACING_SYSTEM.cpp
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <iomanip>
#include <ctime>
#include <cstdlib>
#include <limits>
#include <algorithm>
using namespace std;

struct CustomerProduct {
    string name;
    int quantity;
    double price;
    string expiryDate;
};

struct CartItem {
    string name;
    int quantity;
    double price;
    double total;
};

// Function prototypes
void displayMainMenu();
void displayCatalog(const vector<CustomerProduct>& products);
void addToCart(vector<CartItem>& cart, const vector<CustomerProduct>& products);
void viewCart(const vector<CartItem>& cart);
void checkout(vector<CartItem>& cart);
vector<CustomerProduct> loadProducts();
string generateOrderId();
string getCurrentDateTime();
void saveOrderToFile(const string& customerName, const vector<CartItem>& cart);
void clearCart(vector<CartItem>& cart);
void displayReceipt(const string& customerName, const vector<CartItem>& cart);

int main() {
    vector<CustomerProduct> products = loadProducts();
    vector<CartItem> cart;
    
    cout << "=== Welcome to Our Store ===" << endl;
    cout << "Loaded " << products.size() << " available products" << endl;

    int choice;
    do {
        displayMainMenu();
        cout << "Enter your choice: ";
        cin >> choice;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch(choice) {
            case 1: displayCatalog(products); break;
            case 2: addToCart(cart, products); break;
            case 3: viewCart(cart); break;
            case 4: checkout(cart); break;
            case 5: cout << "Thank you for visiting!\n"; break;
            default: cout << "Invalid choice. Please try again.\n";
        }
    } while(choice != 5);

    return 0;
}

void displayMainMenu() {
    cout << "\n===== Main Menu =====" << endl;
    cout << "1. View Product Catalog" << endl;
    cout << "2. Add Item to Cart" << endl;
    cout << "3. View Cart" << endl;
    cout << "4. Checkout" << endl;
    cout << "5. Exit" << endl;
}

vector<CustomerProduct> loadProducts() {
    vector<CustomerProduct> products;
    ifstream inFile("inventory.csv");
    if (!inFile) {
        cout << "Product catalog currently unavailable. Please try again later." << endl;
        return products;
    }

    string header;
    getline(inFile, header); // Skip header

    string line;
    while (getline(inFile, line)) {
        stringstream ss(line);
        CustomerProduct product;
        string temp;

        // Parse CSV columns (ID,Name,Quantity,X,Y,ExpiryDate,Price)
        getline(ss, temp, ',');  // Skip ID
        getline(ss, product.name, ',');
        getline(ss, temp, ',');
        product.quantity = stoi(temp);
        getline(ss, temp, ',');  // Skip X coordinate
        getline(ss, temp, ',');  // Skip Y coordinate
        getline(ss, product.expiryDate, ',');
        getline(ss, temp, ',');
        product.price = stod(temp);

        if (product.quantity > 0) {
            products.push_back(product);
        }
    }
    return products;
}

void displayCatalog(const vector<CustomerProduct>& products) {
    if (products.empty()) {
        cout << "No products available at the moment." << endl;
        return;
    }

    cout << "\n=== Product Catalog ===" << endl;
    cout << "--------------------------------------------------" << endl;
    cout << left << setw(25) << "Product Name"
         << setw(10) << "In Stock"
         << setw(12) << "Expiry Date"
         << setw(10) << "Price" << endl;
    cout << "--------------------------------------------------" << endl;
    
    for (const auto& product : products) {
        cout << left << setw(25) << product.name
             << setw(10) << product.quantity
             << setw(12) << product.expiryDate
             << "$" << fixed << setprecision(2) << product.price << endl;
    }
    
    cout << "--------------------------------------------------" << endl;
}

void addToCart(vector<CartItem>& cart, const vector<CustomerProduct>& products) {
    if (products.empty()) {
        cout << "No products available to add to cart." << endl;
        return;
    }

    displayCatalog(products);
    string productName;
    cout << "\nEnter the name of the product you want to add: ";
    getline(cin, productName);

    auto it = find_if(products.begin(), products.end(),
        [&productName](const CustomerProduct& p) {
            return p.name == productName;
        });

    if (it == products.end()) {
        cout << "Product not found!" << endl;
        return;
    }

    if (it->quantity <= 0) {
        cout << "This product is currently out of stock." << endl;
        return;
    }

    int quantity;
    cout << "Enter quantity (Available: " << it->quantity << "): ";
    while (!(cin >> quantity) || quantity <= 0 || quantity > it->quantity) {
        cout << "Invalid quantity. Please enter a value between 1 and "
             << it->quantity << ": ";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
    cin.ignore();

    // Update or add to cart
    auto cartIt = find_if(cart.begin(), cart.end(),
        [&productName](const CartItem& item) {
            return item.name == productName;
        });

    if (cartIt != cart.end()) {
        cartIt->quantity += quantity;
        cartIt->total = cartIt->quantity * cartIt->price;
        cout << "Updated quantity in your cart." << endl;
    } else {
        CartItem newItem;
        newItem.name = it->name;
        newItem.quantity = quantity;
        newItem.price = it->price;
        newItem.total = quantity * it->price;
        cart.push_back(newItem);
        cout << "Added to your cart." << endl;
    }
}

void viewCart(const vector<CartItem>& cart) {
    if (cart.empty()) {
        cout << "Your cart is empty." << endl;
        return;
    }

    double grandTotal = 0.0;
    cout << "\n=== Your Shopping Cart ===" << endl;
    cout << "--------------------------------------------------" << endl;
    cout << left << setw(25) << "Product"
         << setw(10) << "Qty"
         << setw(12) << "Unit Price"
         << setw(10) << "Total" << endl;
    cout << "--------------------------------------------------" << endl;
    
    for (const auto& item : cart) {
        cout << left << setw(25) << item.name
             << setw(10) << item.quantity
             << "$" << setw(11) << fixed << setprecision(2) << item.price
             << "$" << fixed << setprecision(2) << item.total << endl;
        grandTotal += item.total;
    }
    
    cout << "--------------------------------------------------" << endl;
    cout << right << setw(47) << "Grand Total: $"
         << fixed << setprecision(2) << grandTotal << endl;
}

void checkout(vector<CartItem>& cart) {
    if (cart.empty()) {
        cout << "Your cart is empty. Nothing to checkout." << endl;
        return;
    }

    viewCart(cart);
    cout << "\nProceed to checkout? (Y/N): ";
    char confirm;
    cin >> confirm;
    cin.ignore();

    if (toupper(confirm) != 'Y') {
        cout << "Checkout cancelled." << endl;
        return;
    }

    string customerName;
    cout << "Enter your name: ";
    getline(cin, customerName);

    displayReceipt(customerName, cart);
    saveOrderToFile(customerName, cart);
    clearCart(cart);
    cout << "\nThank you for your order! It has been sent for processing." << endl;
}

void saveOrderToFile(const string& customerName, const vector<CartItem>& cart) {
    ofstream outFile("orders.csv", ios::app);
    if (!outFile) {
        cerr << "Error: Could not save order. Please contact staff." << endl;
        return;
    }

    // Format: OrderID;Customer;Items;Status;Timestamp
    outFile << generateOrderId() << ";"
            << customerName << ";";
    
    for (size_t i = 0; i < cart.size(); i++) {
        outFile << cart[i].name << ":" << cart[i].quantity;
        if (i < cart.size() - 1) outFile << ",";
    }
    
    outFile << ";Pending;"
            << getCurrentDateTime() << "\n";
}

string generateOrderId() {
    time_t now = time(nullptr);
    tm* tm = localtime(&now);
    char buffer[10];
    strftime(buffer, sizeof(buffer), "%y%m%d", tm);
    return string(buffer) + "-" + to_string(rand() % 9000 + 1000);
}

string getCurrentDateTime() {
    time_t now = time(nullptr);
    tm* tm = localtime(&now);
    char buffer[80];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", tm);
    return string(buffer);
}

void displayReceipt(const string& customerName, const vector<CartItem>& cart) {
    cout << "\n=== ORDER RECEIPT ===" << endl;
    cout << "Date: " << getCurrentDateTime() << endl;
    cout << "Customer: " << customerName << endl;
    cout << "Order ID: " << generateOrderId() << endl;
    cout << "----------------------------------------" << endl;
    
    double grandTotal = 0.0;
    for (const auto& item : cart) {
        cout << left << setw(20) << item.name
             << right << setw(3) << item.quantity << " x "
             << setw(8) << fixed << setprecision(2) << item.price
             << " = " << setw(8) << item.total << endl;
        grandTotal += item.total;
    }
    
    cout << "----------------------------------------" << endl;
    cout << right << setw(35) << "TOTAL: $"
         << fixed << setprecision(2) << grandTotal << endl;
    cout << "========================================" << endl;
}

void clearCart(vector<CartItem>& cart) {
    cart.clear();
}
