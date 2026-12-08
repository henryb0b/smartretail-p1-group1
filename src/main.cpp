// =============================================================================
//  MiiN-SmartRetail - Project P1: Smart Shelf Monitor
//  Fundamentals of Programming (C++17)
//
//  Usage:
//    p1 <data_folder> [store_id] [product_id] [--export <file.csv>] [--compare <old_file.csv>]
//    e.g. p1 data/sample S001 P003 --export alerts.csv
//
//  Build:
//    g++ -std=c++17 -Wall -Wextra src/main.cpp -o bin/p1
//
//  Allowed toolbox (sessions 1-7): functions, struct, vector, string, ifstream/getline,
//  hand-written sorting/searching. NO class, pointer, new/delete, map/set, exception,
//  template, lambda, std::sort.
// =============================================================================
#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <utility>
#include <iomanip>

// ===================== T02 - Structs (Hoang) =====================

// One line of products.csv
struct Product {
    std::string id;
    std::string name;
    std::string category;
    std::string brand;
    long long price = 0;    // VND
    double rating = 0.0;
};

// One line of inventory.csv
struct StockItem {
    std::string storeId;
    std::string productId;
    int stock = 0;
};

// One alert of the store being checked
struct Alert {
    std::string storeId;
    std::string productId;
    std::string name;
    int stock = 0;
    int level = 0;          // 1 = OUT OF STOCK, 2 = CRITICAL, 3 = LOW STOCK
};

// Statistics of one category
struct CategoryStat {
    std::string category;
    int products = 0;
    int alerts = 0;
};

// Command-line options
struct Options {
    std::string dataDir;
    std::string storeId = "S001";   // default from the brief
    std::string productId;          // empty = skip the search part
    std::string exportPath;         // empty = do not write a file
    std::string comparePath;        // empty = do not compare
};
// Prototype of availableElsewhere (T10), needed because printAlerts (T09) is written above it.
std::string availableElsewhere(const std::vector<StockItem>& stockList,
                               const std::string& storeId,
                               const std::string& productId);

// ===================== T02 - parseArgs (Hoang) =====================

// Reads: <data_folder> [store_id] [product_id] [--export <file>] [--compare <file>]
// Returns true and fills opt when the arguments are valid.
// Returns false (and prints the reason to std::cerr) when they are not.
bool parseArgs(const std::vector<std::string>& args, Options& opt) {
    int n = static_cast<int>(args.size());

    if (n < 1) {
        std::cerr << "Error: missing data folder\n";

        return false;
    }

    opt.dataDir = args[0];

    int positional = 0;     // how many of store_id, product_id have been read

    for (int i = 1; i < n; ++i) {
        if (args[i] == "--export" || args[i] == "--compare") {
            if (i + 1 >= n) {
                std::cerr << "Error: " << args[i] << " needs a file name\n";

                return false;
            }

            if (args[i] == "--export") {
                opt.exportPath = args[i + 1];
            }
            else {
                opt.comparePath = args[i + 1];
            }

            ++i;            // skip the file name just read
        }
        else if (args[i].size() >= 2 && args[i].substr(0, 2) == "--") {
            std::cerr << "Error: unknown option " << args[i] << '\n';

            return false;
        }
        else if (positional == 0) {
            opt.storeId = args[i];
            ++positional;
        }
        else if (positional == 1) {
            opt.productId = args[i];
            ++positional;
        }
        else {
            std::cerr << "Error: too many arguments: " << args[i] << '\n';

            return false;
        }
    }

    return true;
}

// ===================== T03 - stockLevel, statusName (Thong) =====================

// Returns priority level for a stock value:
//   stock == 0      -> 1 (OUT OF STOCK, highest priority)
//   1 <= stock <= 2 -> 2 (CRITICAL)
//   3 <= stock <= 5 -> 3 (LOW STOCK)
//   stock > 5       -> 0 (no alert / AVAILABLE)
int stockLevel(int stock) {
    int level;

    if (stock == 0) {
        level = 1;
    }
    else if (stock <= 2) {
        level = 2;
    }
    else if (stock <= 5) {
        level = 3;
    }
    else {
        level = 0;
    }

    return level;
}

// Returns the status label for a priority level:
//   1 -> "OUT OF STOCK"
//   2 -> "CRITICAL"
//   3 -> "LOW STOCK"
//   0 (or other) -> "AVAILABLE"
std::string statusName(int level) {
    std::string name;

    if (level == 1) {
        name = "OUT OF STOCK";
    }
    else if (level == 2) {
        name = "CRITICAL";
    }
    else if (level == 3) {
        name = "LOW STOCK";
    }
    else {
        name = "AVAILABLE";
    }

    return name;
}

// ===================== T04 - splitLine, isInteger, loadProducts (Tram) =====================
// Check whether string s is a valid non-negative integer.
bool isInteger(const std::string& s) {
    if (s.empty()) {
        return false;
    }

    int i = 0;
    while (i < static_cast<int>(s.size())) {
        if (s[i] < '0' || s[i] > '9') {
            return false;
        }
        i = i + 1;
    }

    return true;
}

// Separate a line of CSV data by commas ',' and remove the '\r' at the end of the line if present.
std::vector<std::string> splitLine(std::string line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    std::vector<std::string> cols;
    std::string current = "";
    int i = 0;

    while (i < static_cast<int>(line.size())) {
        if (line[i] == ',') {
            cols.push_back(current);
            current = "";
        } else {
            current += line[i];
        }
        i = i + 1;
    }

    cols.push_back(current);
    return cols;
}

// Convert a string to a long long value (as in, has passed isInteger))
long long parsePrice(const std::string& s) {
    long long value = 0;
    for (int i = 0; i < static_cast<int>(s.size()); i++) {
        int digit = s[i] - '0';
        value = value * 10 + digit;
    }
    return value;
}

// Validate and convert the rating (non-negative number in [0.0, 5.0], supporting one or more decimal places)
bool parseRating(const std::string& s, double& outRating) {
    if (s.empty()) {
        return false;
    }

    int dotCount = 0;
    int digitCount = 0;
    int i = 0;

    while (i < static_cast<int>(s.size())) {
        if (s[i] == '.') {
            dotCount = dotCount + 1;
            if (dotCount > 1) {
                return false;
            }
        } else if (s[i] >= '0' && s[i] <= '9') {
            digitCount = digitCount + 1;
        } else {
            return false;
        }
        i = i + 1;
    }

    if (digitCount == 0) {
        return false;
    }

    double parsed = 0.0;
    bool afterDot = false;
    double decimalPlace = 0.1;
    i = 0;

    while (i < static_cast<int>(s.size())) {
        if (s[i] == '.') {
            afterDot = true;
        } else {
            int digit = s[i] - '0';
            if (!afterDot) {
                parsed = parsed * 10.0 + static_cast<double>(digit);
            } else {
                parsed = parsed + static_cast<double>(digit) * decimalPlace;
                decimalPlace = decimalPlace * 0.1;
            }
        }
        i = i + 1;
    }

    if (parsed < 0.0 || parsed > 5.0) {
        return false;
    }

    outRating = parsed;
    return true;
}

// Check for duplicate product_id (keep the first record)
bool hasDuplicateID(const std::string& productId, const std::vector<Product>& products) {
    for (int i = 0; i < static_cast<int>(products.size()); i++) {
        if (products[i].id == productId) {
            return true;
        }
    }
    return false;
}

// Read products.csv, validate the data, flag any erroneous rows, and load the data into the products table.
bool loadProducts(const std::string& path, std::vector<Product>& products) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Error: cannot open file " << path << "\n";
        return false;
    }

    int lineNumber = 1;
    std::string line;

    if (!std::getline(file, line)) {
        file.close();
        return true;
    }

    while (std::getline(file, line)) {
        lineNumber = lineNumber + 1;
        std::vector<std::string> cols = splitLine(line);

        if (cols.size() != 6) {
            std::cerr << "Warning (line " << lineNumber << "): expected 6 columns, got "
                      << cols.size() << ". Row skipped.\n";
            continue;
        }

        bool validPrice = isInteger(cols[4]);
        double parsedRating = 0.0;
        bool validRating = parseRating(cols[5], parsedRating);
        bool isDuplicateID = hasDuplicateID(cols[0], products);

        if (!cols[0].empty() && validPrice && validRating && !isDuplicateID) {
            Product p;
            p.id = cols[0];
            p.name = cols[1];
            p.category = cols[2];
            p.brand = cols[3];
            p.price = parsePrice(cols[4]);
            p.rating = parsedRating;
            products.push_back(p);
        } else {
            std::cerr << "Warning (line " << lineNumber << "): invalid product data. Row skipped.\n";
        }
    }

    file.close();
    return true;
}

// ===================== T05 - sortProducts, findProduct, binarySearch (Hoang) =====================

// Sorts products by id in ascending order (selection sort).
void sortProducts(std::vector<Product>& products) {
    int n = static_cast<int>(products.size());

    for (int start = 0; start < n - 1; ++start) {
        int smallest = start;

        for (int i = start + 1; i < n; ++i) {
            if (products[i].id < products[smallest].id) {
                smallest = i;
            }
        }

        std::swap(products[start], products[smallest]);
    }
}

// Precondition: products are sorted ascending by id.
// Returns the index of id in [low, high], or -1 if not found.
int binarySearch(const std::vector<Product>& products, const std::string& id, int low, int high) {
    if (low > high) {
        return -1;      // Base case: not found.
    }

    int mid = low + (high - low) / 2;

    if (products[mid].id == id) {
        return mid;     // Base case: found.
    }

    int result;

    if (products[mid].id < id) {
        result = binarySearch(products, id, mid + 1, high);
    }
    else {
        result = binarySearch(products, id, low, mid - 1);
    }

    return result;
}

// Returns the index of id in the sorted products, or -1 if not found.
int findProduct(const std::vector<Product>& products, const std::string& id) {
    int high = static_cast<int>(products.size()) - 1;
    int result = binarySearch(products, id, 0, high);

    return result;
}

// ===================== T06 - loadStock (Tram) =====================

bool isSkippableChar(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

// Remove leading/trailing whitespace and '\r' characters from a CSV field
std::string trimField(const std::string& text) {
    int n = static_cast<int>(text.size());
    int start = 0;
    while (start < n && isSkippableChar(text[start])) {
        ++start;
    }
    if (start == n) {
        return "";
    }

    int end = n - 1;
    while (end > start && isSkippableChar(text[end])) {
        --end;
    }
    return text.substr(start, static_cast<std::size_t>(end - start + 1));
}

// Validate non-negative integer using T04's isInteger and check int overflow
bool parseStock(const std::string& text, int& outValue) {
    if (!isInteger(text)) {
        return false;
    }

    long long value = 0;
    int n = static_cast<int>(text.size());
    for (int i = 0; i < n; ++i) {
        value = value * 10 + (text[i] - '0');
        if (value > 2147483647LL) {
            return false;
        }
    }

    outValue = static_cast<int>(value);
    return true;
}

// Linear search for an existing (storeId, productId) key in stockList
int findStockItem(const std::vector<StockItem>& stockList,
                  const std::string& storeId,
                  const std::string& productId) {
    int n = static_cast<int>(stockList.size());
    for (int i = 0; i < n; ++i) {
        if (stockList[i].storeId == storeId && stockList[i].productId == productId) {
            return i;
        }
    }
    return -1;
}

// Load inventory records for all stores from inventory.csv into stockList
// Precondition: products must be sorted by id ascending (findProduct uses binary search)
bool loadStock(const std::string& path,
               const std::vector<Product>& products,
               std::vector<StockItem>& stockList) {
    std::ifstream file(path);
    if (!file) {
        std::cerr << "Error: cannot open file " << path << '\n';
        return false;
    }

    stockList.clear();
    std::string line;
    int lineNum = 1;

    // Skip the header row (store_id,product_id,stock)
    if (!std::getline(file, line)) {
        file.close();
        return true;
    }

    while (std::getline(file, line)) {
        ++lineNum;

        std::string cleanLine = trimField(line);
        if (cleanLine.empty()) {
            continue;
        }

        std::vector<std::string> cols = splitLine(cleanLine);
        if (static_cast<int>(cols.size()) != 3) {
            std::cerr << "Warning (line " << lineNum << "): expected 3 columns, got "
                      << cols.size() << ". Row skipped.\n";
            continue;
        }

        std::string storeId = trimField(cols[0]);
        std::string productId = trimField(cols[1]);
        std::string stockStr = trimField(cols[2]);

        if (storeId.empty() || productId.empty()) {
            std::cerr << "Warning (line " << lineNum
                      << "): empty store_id or product_id. Row skipped.\n";
            continue;
        }

        int stockVal = 0;
        if (!parseStock(stockStr, stockVal)) {
            std::cerr << "Warning (line " << lineNum << "): invalid stock '" << stockStr
                      << "'. Row skipped.\n";
            continue;
        }

        if (findProduct(products, productId) == -1) {
            std::cerr << "Warning (line " << lineNum << "): product_id '" << productId
                      << "' not found in products.csv. Row skipped.\n";
            continue;
        }

        // Keep the first occurrence when a duplicate (storeId, productId) key appears
        if (findStockItem(stockList, storeId, productId) != -1) {
            std::cerr << "Warning (line " << lineNum << "): duplicate key (" << storeId
                      << ", " << productId << "). Row skipped.\n";
            continue;
        }

        StockItem item{storeId, productId, stockVal};
        stockList.push_back(item);
    }

    file.close();
    return true;
}

// ===================== T07 - printStoreTable, Summary (Thong) =====================

// Counts products in a given store for each status level.
void countByLevel(const std::vector<StockItem>& stock,
                  const std::string& storeId,
                  int& outCount,
                  int& critCount,
                  int& lowCount,
                  int& availCount) {
    outCount = 0;
    critCount = 0;
    lowCount = 0;
    availCount = 0;

    int n = static_cast<int>(stock.size());
    for (int i = 0; i < n; ++i) {
        if (stock[i].storeId != storeId) {
            continue;
        }

        int level = stockLevel(stock[i].stock);
        if (level == 1) {
            ++outCount;
        }
        else if (level == 2) {
            ++critCount;
        }
        else if (level == 3) {
            ++lowCount;
        }
        else {
            ++availCount;
        }
    }
}

// Prints the shelf status table and summary for a single store.
void printStoreTable(const std::vector<StockItem>& stock,
                     const std::string& storeId) {
    std::cout << "SMART SHELF REPORT - " << storeId << '\n';
    std::cout << "--------------------------------\n";
    std::cout << std::left << std::setw(8) << "Product"
              << std::right << std::setw(6) << "Stock"
              << "    " << "Status\n";

    bool hasItem = false;
    std::string lowestId;
    int lowestStock = 0;

    bool hasUrgent = false;
    std::string urgentId;
    int urgentLevel = 0;
    int urgentStock = 0;

    int n = static_cast<int>(stock.size());
    for (int i = 0; i < n; ++i) {
        if (stock[i].storeId != storeId) {
            continue;
        }

        int level = stockLevel(stock[i].stock);
        std::string status = statusName(level);

        std::cout << std::left << std::setw(8) << stock[i].productId
                  << std::right << std::setw(6) << stock[i].stock
                  << "    " << status << '\n';

        if (!hasItem || stock[i].stock < lowestStock ||
            (stock[i].stock == lowestStock && stock[i].productId < lowestId)) {
            hasItem = true;
            lowestStock = stock[i].stock;
            lowestId = stock[i].productId;
        }

        if (level > 0) {
            if (!hasUrgent || level < urgentLevel ||
                (level == urgentLevel && stock[i].stock < urgentStock) ||
                (level == urgentLevel && stock[i].stock == urgentStock &&
                 stock[i].productId < urgentId)) {
                hasUrgent = true;
                urgentLevel = level;
                urgentStock = stock[i].stock;
                urgentId = stock[i].productId;
            }
        }
    }

    if (!hasItem) {
        std::cout << "No products for store " << storeId << '\n';
    }

    int outCount = 0;
    int critCount = 0;
    int lowCount = 0;
    int availCount = 0;
    countByLevel(stock, storeId, outCount, critCount, lowCount, availCount);

    std::cout << "Summary\n";
    std::cout << "Out of stock : " << outCount << '\n';
    std::cout << "Critical     : " << critCount << '\n';
    std::cout << "Low stock    : " << lowCount << '\n';
    std::cout << "Available    : " << availCount << '\n';

    if (hasItem) {
        std::cout << "Lowest stock : " << lowestId << " (" << lowestStock << ")\n";
    }
    else {
        std::cout << "Lowest stock : none\n";
    }

    if (hasUrgent) {
        std::cout << "Most urgent  : " << urgentId << '\n';
    }
    else {
        std::cout << "Most urgent  : none\n";
    }
}

// ===================== T08 - addCategory, sortCategories, printCategories (Thong) =====================

// Adds one product to the statistics of its category.
// The first product of a category creates a new CategoryStat.
void addCategory(std::vector<CategoryStat>& stats,
                 const std::string& category,
                 bool isAlert) {
    int found = -1;

    int n = static_cast<int>(stats.size());
    for (int i = 0; i < n; ++i) {
        if (stats[i].category == category) {
            found = i;
            break;
        }
    }

    if (found == -1) {
        CategoryStat newStat;
        newStat.category = category;
        stats.push_back(newStat);
        found = static_cast<int>(stats.size()) - 1;
    }

    ++stats[found].products;

    if (isAlert) {
        ++stats[found].alerts;
    }
}

// Sorts the categories by name in ascending order (selection sort).
void sortCategories(std::vector<CategoryStat>& stats) {
    int n = static_cast<int>(stats.size());

    for (int start = 0; start < n - 1; ++start) {
        int smallest = start;

        for (int i = start + 1; i < n; ++i) {
            if (stats[i].category < stats[smallest].category) {
                smallest = i;
            }
        }

        std::swap(stats[start], stats[smallest]);
    }
}

// Prints the BY CATEGORY table of one store: products and alerts per category,
// sorted by category name.
// Precondition: products are sorted by id (findProduct uses binary search).
void printCategories(const std::vector<StockItem>& stock,
                     const std::vector<Product>& products,
                     const std::string& storeId) {
    std::vector<CategoryStat> stats;

    int n = static_cast<int>(stock.size());
    for (int i = 0; i < n; ++i) {
        if (stock[i].storeId != storeId) {
            continue;
        }

        int index = findProduct(products, stock[i].productId);
        if (index == -1) {
            continue;   // loadStock already skips unknown products; kept as a safety check
        }

        bool isAlert = stockLevel(stock[i].stock) > 0;
        addCategory(stats, products[index].category, isAlert);
    }

    sortCategories(stats);

    std::cout << "\nBY CATEGORY\n";
    std::cout << std::left << std::setw(18) << "Category"
              << std::right << std::setw(8) << "Products"
              << std::setw(8) << "Alerts" << '\n';

    int count = static_cast<int>(stats.size());
    for (int i = 0; i < count; ++i) {
        std::cout << std::left << std::setw(18) << stats[i].category
                  << std::right << std::setw(8) << stats[i].products
                  << std::setw(8) << stats[i].alerts << '\n';
    }

    if (count == 0) {
        std::cout << "none\n";
    }
}

// ===================== T09 - buildAlerts, sortAlerts (Tram) =====================

// Compare two alerts: priority (level) asc -> stock asc -> productId asc.
// Returns true if alert 'a' should come before alert 'b'.
bool comesBefore(const Alert& a, const Alert& b) {
    bool result = false;

    if (a.level != b.level) {
        result = (a.level < b.level);
    } else if (a.stock != b.stock) {
        result = (a.stock < b.stock);
    } else {
        result = (a.productId < b.productId);
    }

    return result;
}

// Build the list of alerts (non-AVAILABLE items) for one store.
// Precondition: products is sorted by id (for findProduct),
// and stockList has no duplicate (storeId, productId) rows (handled by loadStock).
std::vector<Alert> buildAlerts(const std::vector<Product>& products,
                               const std::vector<StockItem>& stockList,
                               const std::string& storeId) {
    std::vector<Alert> alerts;
    int n = static_cast<int>(stockList.size());

    for (int i = 0; i < n; ++i) {
        if (stockList[i].storeId == storeId) {
            int level = stockLevel(stockList[i].stock);

            if (level != 0) {
                int prodIdx = findProduct(products, stockList[i].productId);

                if (prodIdx != -1) {
                    Alert alert;
                    alert.storeId = stockList[i].storeId;
                    alert.productId = stockList[i].productId;
                    alert.name = products[prodIdx].name;
                    alert.stock = stockList[i].stock;
                    alert.level = level;
                    alerts.push_back(alert);
                }
            }
        }
    }

    return alerts;
}

// Sort alerts in place using bubble sort with early exit.
void sortAlerts(std::vector<Alert>& alerts) {
    int n = static_cast<int>(alerts.size());

    for (int pass = 0; pass < n - 1; ++pass) {
        bool swapped = false;

        for (int i = 0; i < n - 1 - pass; ++i) {
            bool shouldSwap = comesBefore(alerts[i + 1], alerts[i]);

            if (shouldSwap) {
                std::swap(alerts[i], alerts[i + 1]);
                swapped = true;
            }
        }

        if (!swapped) {
            break;
        }
    }
}

// Print the sorted alert list with aligned columns.
// T10: each line ends with the other stores that still have the product AVAILABLE.
void printAlerts(const std::vector<Alert>& alerts, const std::vector<StockItem>& stockList) {
    int n = static_cast<int>(alerts.size());
    std::cout << "\nALERTS (highest priority first) - " << n << " alerts\n";

    for (int i = 0; i < n; ++i) {
        std::string status = statusName(alerts[i].level);
        std::string tag = "[" + status + "]";
        std::string others = availableElsewhere(stockList, alerts[i].storeId, alerts[i].productId);

        std::cout << std::right << std::setw(2) << (i + 1) << ". "
                  << std::left << std::setw(15) << tag
                  << std::left << std::setw(6) << alerts[i].productId;

        if (alerts[i].stock > 0) {
            std::cout << std::left << std::setw(27) << alerts[i].name
                      << " stock " << alerts[i].stock;
        } else if (others != "") {
            std::cout << std::left << std::setw(27) << alerts[i].name
                      << "        ";   // keep the "stock N" column empty
        } else {
            std::cout << alerts[i].name;
        }

        if (others != "") {
            std::cout << "   in stock at: " << others;
        }
        std::cout << '\n';
    }

    std::cout << std::right;
}
// ===================== T10 - availableElsewhere (Hoang) =====================

// List the other stores where the product is AVAILABLE (stock >= 6, level 0),
// in file order, as "S001 (34), S003 (25)". Returns "" when there is none.
// Only reports where stock is; it does not compute transfer quantities.
std::string availableElsewhere(const std::vector<StockItem>& stockList,
                               const std::string& storeId,
                               const std::string& productId) {
    std::string result = "";
    int n = static_cast<int>(stockList.size());

    for (int i = 0; i < n; ++i) {
        bool sameProduct = (stockList[i].productId == productId);
        bool otherStore = (stockList[i].storeId != storeId);

        if (sameProduct && otherStore && stockLevel(stockList[i].stock) == 0) {
            if (result != "") {
                result += ", ";
            }
            result += stockList[i].storeId + " (" + std::to_string(stockList[i].stock) + ")";
        }
    }

    return result;
}

// ===================== T11 - searchProduct (Hoang) =====================

// Search one product given on the command line (opt.productId) in one store.
// Prints one line: the product's stock and status in the store, or says clearly
// that the id is not in the catalogue or that the store has no row for it.
// An empty productId means no search was asked for, so nothing is printed.
void searchProduct(const std::vector<Product>& products,
                   const std::vector<StockItem>& stockList,
                   const std::string& storeId,
                   const std::string& productId) {
    if (productId == "") {
        return;
    }

    std::cout << "SEARCH " << productId << ": ";

    int productIndex = findProduct(products, productId);
    if (productIndex == -1) {
        std::cout << productId << " not found in the catalogue\n";
        return;
    }

    std::string name = products[productIndex].name;
    int stockIndex = findStockItem(stockList, storeId, productId);
    if (stockIndex == -1) {
        std::cout << productId << " " << name << " | not stocked in store " << storeId << '\n';
        return;
    }

    int stock = stockList[stockIndex].stock;
    std::cout << productId << " " << name << " | stock " << stock
              << " | " << statusName(stockLevel(stock)) << '\n';
}

// ===================== T12 - printChain (Tram) =====================

// Sorts store IDs in ascending order (selection sort).
void sortStores(std::vector<std::string>& stores) {
    int n = static_cast<int>(stores.size());

    for (int start = 0; start < n - 1; ++start) {
        int smallest = start;

        for (int i = start + 1; i < n; ++i) {
            if (stores[i] < stores[smallest]) {
                smallest = i;
            }
        }

        std::swap(stores[start], stores[smallest]);
    }
}

// Collects unique store IDs from stockList and returns them sorted ascending.
std::vector<std::string> collectStores(const std::vector<StockItem>& stockList) {
    std::vector<std::string> stores;
    int m = static_cast<int>(stockList.size());

    for (int i = 0; i < m; ++i) {
        bool found = false;
        int s = static_cast<int>(stores.size());

        for (int j = 0; j < s; ++j) {
            if (stores[j] == stockList[i].storeId) {
                found = true;
                break;
            }
        }

        if (!found) {
            stores.push_back(stockList[i].storeId);
        }
    }

    sortStores(stores);
    return stores;
}

// Prints the CHAIN SUMMARY table: product counts by status level for every store,
// sorted by store ID ascending.
void printChain(const std::vector<StockItem>& stockList) {
    std::vector<std::string> stores = collectStores(stockList);

    std::cout << "\nCHAIN SUMMARY\n";
    std::cout << std::left << std::setw(8) << "Store"
              << std::right << std::setw(6) << "Out"
              << std::setw(6) << "Crit"
              << std::setw(6) << "Low"
              << std::setw(7) << "Avail" << '\n';

    int n = static_cast<int>(stores.size());
    for (int i = 0; i < n; ++i) {
        int outCount = 0;
        int critCount = 0;
        int lowCount = 0;
        int availCount = 0;
        countByLevel(stockList, stores[i], outCount, critCount, lowCount, availCount);

        std::cout << std::left << std::setw(8) << stores[i]
                  << std::right << std::setw(6) << outCount
                  << std::setw(6) << critCount
                  << std::setw(6) << lowCount
                  << std::setw(7) << availCount << '\n';
    }

    if (n == 0) {
        std::cout << "none\n";
    }
}

// ===================== T13 - exportAlerts (Hoang) =====================

// Write the sorted alert list to a CSV file (--export <file.csv>), one alert per line,
// in the same order as the ALERTS section, after the header line.
// Returns false (and prints an error) when the file cannot be opened.
bool exportAlerts(const std::string& path, const std::vector<Alert>& alerts) {
    std::ofstream file(path);
    if (!file.is_open()) {
        std::cerr << "Error: cannot open file " << path << " for writing\n";
        return false;
    }

    file << "store_id,product_id,name,stock,status\n";

    int n = static_cast<int>(alerts.size());
    for (int i = 0; i < n; ++i) {
        file << alerts[i].storeId << ','
             << alerts[i].productId << ','
             << alerts[i].name << ','
             << alerts[i].stock << ','
             << statusName(alerts[i].level) << '\n';
    }

    file.close();
    std::cout << "Exported " << n << " alerts to " << path << '\n';
    return true;
}

// ===================== T14 - compareAlerts (Tram) =====================

// Linear search for an alert matching (storeId, productId).
// Returns its index in alerts, or -1 if not found.
int findAlert(const std::vector<Alert>& alerts,
              const std::string& storeId,
              const std::string& productId) {
    int n = static_cast<int>(alerts.size());

    for (int i = 0; i < n; ++i) {
        if (alerts[i].storeId == storeId && alerts[i].productId == productId) {
            return i;
        }
    }

    return -1;
}

// Reads a previous --export CSV file (store_id,product_id,name,stock,status)
// for targetStoreId into oldAlerts. Skips rows from other stores, invalid rows
// (including mismatched status), and duplicate keys with warnings to std::cerr.
// Returns false if the file cannot be opened.
bool loadOldAlerts(const std::string& oldPath,
                   const std::string& targetStoreId,
                   std::vector<Alert>& oldAlerts) {
    std::ifstream file(oldPath);
    if (!file) {
        std::cerr << "Error: cannot open compare file " << oldPath << '\n';
        return false;
    }

    oldAlerts.clear();
    std::string line;
    int lineNum = 1;

    // Skip the header row (store_id,product_id,name,stock,status)
    if (!std::getline(file, line)) {
        file.close();
        return true;
    }

    while (std::getline(file, line)) {
        ++lineNum;

        std::string cleanLine = trimField(line);
        if (cleanLine.empty()) {
            continue;
        }

        std::vector<std::string> cols = splitLine(cleanLine);
        if (static_cast<int>(cols.size()) != 5) {
            std::cerr << "Warning (compare line " << lineNum << "): expected 5 columns, got "
                      << cols.size() << ". Row skipped.\n";
            continue;
        }

        std::string storeId = trimField(cols[0]);
        std::string productId = trimField(cols[1]);
        std::string name = trimField(cols[2]);
        std::string stockStr = trimField(cols[3]);
        std::string statusStr = trimField(cols[4]);

        if (storeId.empty() || productId.empty() || statusStr.empty()) {
            std::cerr << "Warning (compare line " << lineNum
                      << "): empty store_id, product_id, or status. Row skipped.\n";
            continue;
        }

        if (storeId != targetStoreId) {
            std::cerr << "Warning (compare line " << lineNum << "): store_id '" << storeId
                      << "' does not match store '" << targetStoreId << "'. Row skipped.\n";
            continue;
        }

        int stockVal = 0;
        if (!parseStock(stockStr, stockVal)) {
            std::cerr << "Warning (compare line " << lineNum << "): invalid stock '" << stockStr
                      << "'. Row skipped.\n";
            continue;
        }

        int level = stockLevel(stockVal);
        if (level == 0) {
            std::cerr << "Warning (compare line " << lineNum << "): stock " << stockVal
                      << " is not an alert. Row skipped.\n";
            continue;
        }

        std::string expectedStatus = statusName(level);
        if (statusStr != expectedStatus) {
            std::cerr << "Warning (compare line " << lineNum << "): status '" << statusStr
                      << "' does not match stock " << stockVal << " (expected '"
                      << expectedStatus << "'). Row skipped.\n";
            continue;
        }

        if (findAlert(oldAlerts, storeId, productId) != -1) {
            std::cerr << "Warning (compare line " << lineNum << "): duplicate alert ("
                      << storeId << ", " << productId << "). Row skipped.\n";
            continue;
        }

        Alert alert;
        alert.storeId = storeId;
        alert.productId = productId;
        alert.name = name;
        alert.stock = stockVal;
        alert.level = level;
        oldAlerts.push_back(alert);
    }

    file.close();
    return true;
}

// Prints one group of alerts (either New alerts or Resolved alerts).
void printAlertGroup(const std::string& title, const std::vector<Alert>& alerts) {
    int n = static_cast<int>(alerts.size());
    std::cout << title << " (" << n << "):\n";

    if (n == 0) {
        std::cout << "  none\n";
        return;
    }

    for (int i = 0; i < n; ++i) {
        std::string status = statusName(alerts[i].level);
        std::string tag = "[" + status + "]";

        std::cout << std::right << std::setw(2) << (i + 1) << ". "
                  << std::left << std::setw(15) << tag
                  << std::left << std::setw(6) << alerts[i].storeId
                  << std::left << std::setw(6) << alerts[i].productId;

        if (alerts[i].stock > 0) {
            std::cout << std::left << std::setw(27) << alerts[i].name
                      << " stock " << alerts[i].stock;
        } else {
            std::cout << alerts[i].name;
        }
        std::cout << '\n';
    }

    std::cout << std::right;
}

// Compares currentAlerts for storeId against a previously exported alerts CSV at oldPath.
// Prints newly appeared alerts and resolved alerts.
// Returns false if oldPath cannot be opened.
bool compareAlerts(const std::string& oldPath,
                   const std::string& storeId,
                   const std::vector<Alert>& currentAlerts) {
    std::vector<Alert> oldAlerts;
    if (!loadOldAlerts(oldPath, storeId, oldAlerts)) {
        return false;
    }

    std::vector<Alert> newAlerts;
    int curCount = static_cast<int>(currentAlerts.size());
    for (int i = 0; i < curCount; ++i) {
        if (findAlert(oldAlerts, currentAlerts[i].storeId, currentAlerts[i].productId) == -1) {
            newAlerts.push_back(currentAlerts[i]);
        }
    }

    std::vector<Alert> resolvedAlerts;
    int oldCount = static_cast<int>(oldAlerts.size());
    for (int i = 0; i < oldCount; ++i) {
        if (findAlert(currentAlerts, oldAlerts[i].storeId, oldAlerts[i].productId) == -1) {
            resolvedAlerts.push_back(oldAlerts[i]);
        }
    }

    sortAlerts(resolvedAlerts);

    std::cout << "\nCOMPARE ALERTS (vs " << oldPath << ")\n";
    printAlertGroup("New alerts", newAlerts);
    printAlertGroup("Resolved alerts", resolvedAlerts);

    return true;
}

// ===================== main =====================

int main(int argc, char* argv[]) {
        // Copy argv into a vector so other functions do not use pointers.
    std::vector<std::string> args;

    for (int i = 1; i < argc; ++i) {
        args.push_back(argv[i]);
    }

    Options opt;

    if (!parseArgs(args, opt)) {
        std::cerr << "Usage: p1 <data_folder> [store_id] [product_id] "
                  << "[--export <file.csv>] [--compare <old_file.csv>]\n";

        return 1;
    }

    // M2: read products.csv and inventory.csv into vectors (bad rows are skipped with warnings).
    std::vector<Product> products;

    if (!loadProducts(opt.dataDir + "/products.csv", products)) {
        return 1;
    }

    sortProducts(products);    // findProduct (used by loadStock) needs products sorted by id

    std::vector<StockItem> stockList;

    if (!loadStock(opt.dataDir + "/inventory.csv", products, stockList)) {
        return 1;
    }

    // M3 report: T07 store table & summary, T08 category statistics (later tasks T09-T14 follow here)
    printStoreTable(stockList, opt.storeId);
    printCategories(stockList, products, opt.storeId);

    // M3 report: T12 chain summary
    printChain(stockList);

    // M3 report: T09 build, sort, and print alerts
    std::vector<Alert> alerts = buildAlerts(products, stockList, opt.storeId);
    sortAlerts(alerts);
    printAlerts(alerts, stockList);   // T10 adds "in stock at" to each line

    // M3 report: T11 search one product (skipped when no product_id is given)
    searchProduct(products, stockList, opt.storeId, opt.productId);

    // Extension: T14 compare current alerts against a previous export CSV
    // Runs before exportAlerts so using the same file for --compare and --export works.
    if (!opt.comparePath.empty()) {
        if (!compareAlerts(opt.comparePath, opt.storeId, alerts)) {
            return 1;
        }
    }

    // M3 report: T13 export the alert list (only when --export is given)
    if (opt.exportPath != "") {
        if (!exportAlerts(opt.exportPath, alerts)) {
            return 1;
        }
    }

    return 0;
}
