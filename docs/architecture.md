# Architecture – SmartRetail P1 (Smart Shelf Monitor)

Final version. It describes the program as it is in `src/main.cpp` (tasks T02–T14). All function and struct names below are the names used in the code.

Task flowcharts and pseudocode: see [`docs/flowcharts/`](flowcharts/).

## 1. Overall program flow

`main` reads the command-line arguments, loads `products.csv`, sorts the catalogue, loads `inventory.csv`, then prints the report: store table and summary, category statistics, chain summary, sorted alerts with the other stores that have stock, and the product search. With `--compare` it then compares the alerts with an old alert file, and with `--export` it writes the alerts to a CSV file. If the arguments are wrong or a file cannot be opened, the program prints an error on `cerr` and returns `1`.

![Main flowchart](images/main-flow.drawio.png)

Pseudocode of `main`:

    args = argv[1] .. argv[argc - 1]
    IF NOT parseArgs(args, opt) THEN
        PRINT Usage TO cerr
        RETURN 1
    IF NOT loadProducts(opt.dataDir + "/products.csv", products) THEN
        RETURN 1                       // loadProducts printed the error
    sortProducts(products)             // findProduct needs products sorted by id
    IF NOT loadStock(opt.dataDir + "/inventory.csv", products, stockList) THEN
        RETURN 1                       // loadStock printed the error
    printStoreTable(stockList, opt.storeId)                  // T07
    printCategories(stockList, products, opt.storeId)        // T08
    printChain(stockList)                                    // T12
    alerts = buildAlerts(products, stockList, opt.storeId)   // T09
    sortAlerts(alerts)                                       // T09
    printAlerts(alerts, stockList)                           // T09 + T10 "in stock at"
    searchProduct(products, stockList, opt.storeId, opt.productId)   // T11, skipped if no product_id
    IF opt.comparePath is given THEN                         // T14, before export
        IF NOT compareAlerts(opt.comparePath, opt.storeId, alerts) THEN
            RETURN 1
    IF opt.exportPath is given THEN                          // T13
        IF NOT exportAlerts(opt.exportPath, alerts) THEN
            RETURN 1
    RETURN 0

`compareAlerts` runs before `exportAlerts`, so the same file can be given to `--compare` and `--export`: it is compared first and then overwritten with the current alerts.

## 2. Core function: `stockLevel(stock)` (T03)

The core function of the brief (section 5, session 1 row) classifies one stock quantity. The order of the tests matters: `stock == 0` is tested first, then the boundaries use `<=`.

| stock | `stockLevel` | `statusName` |
|---|---|---|
| 0 | 1 | OUT OF STOCK |
| 1–2 | 2 | CRITICAL |
| 3–5 | 3 | LOW STOCK |
| > 5 | 0 | AVAILABLE (no alert) |

![Flowchart stockLevel and statusName](flowcharts/T03-stock-level.drawio.png)

Pseudocode:

    FUNCTION stockLevel(stock)
        IF stock = 0 THEN level = 1
        ELSE IF stock <= 2 THEN level = 2
        ELSE IF stock <= 5 THEN level = 3
        ELSE level = 0
        RETURN level

Full details and boundary tests (0, 1, 2, 3, 5, 6): [`flowcharts/T03-stock-level.md`](flowcharts/T03-stock-level.md).

`stockLevel` is used by every part of the report: the store table and summary (T07), the category alerts (T08), the alert list (T09), `in stock at` (T10), the search (T11), the chain summary (T12) and the check of old alert files (T14).

## 3. Functions and data

### Call tree

Each function calls the functions indented under it. A function that appears again under another caller is the same function.

```text
main
├── parseArgs                         (T02)
├── loadProducts                      (T04)
│   ├── splitLine
│   ├── isInteger
│   ├── parsePrice
│   ├── parseRating
│   └── hasDuplicateID
├── sortProducts                      (T05, selection sort)
├── loadStock                         (T06)
│   ├── trimField
│   │   └── isSkippableChar
│   ├── splitLine
│   ├── parseStock
│   │   └── isInteger
│   ├── findProduct                   (T05)
│   │   └── binarySearch              (T05, recursive)
│   └── findStockItem
├── printStoreTable                   (T07)
│   ├── stockLevel, statusName        (T03)
│   └── countByLevel
├── printCategories                   (T08)
│   ├── stockLevel, findProduct
│   ├── addCategory
│   └── sortCategories                (selection sort)
├── printChain                        (T12)
│   ├── collectStores
│   │   └── sortStores                (selection sort)
│   └── countByLevel
├── buildAlerts                       (T09)
│   └── stockLevel, findProduct
├── sortAlerts                        (T09, bubble sort)
│   └── comesBefore
├── printAlerts                       (T09)
│   ├── statusName
│   └── availableElsewhere            (T10)
│       └── stockLevel
├── searchProduct                     (T11)
│   └── findProduct, findStockItem, stockLevel, statusName
├── compareAlerts                     (T14, extension --compare)
│   ├── loadOldAlerts
│   │   └── splitLine, trimField, parseStock, stockLevel, statusName, findAlert
│   ├── findAlert
│   ├── sortAlerts
│   └── printAlertGroup
│       └── statusName
└── exportAlerts                      (T13)
    └── statusName
```

### Main functions

| Function | Task | Purpose |
|---|---|---|
| `parseArgs(args, opt)` | T02 | Reads `<data_folder> [store_id] [product_id] [--export <file>] [--compare <file>]` into `Options`; returns `false` if the arguments are wrong. |
| `stockLevel(stock)`, `statusName(level)` | T03 | Core function: stock → level 0–3, and level → status text. |
| `loadProducts(path, products)` | T04 | Reads `products.csv`, skips invalid lines with a warning that gives the line number. |
| `sortProducts`, `binarySearch`, `findProduct` | T05 | Selection sort of the catalogue by id; recursive binary search by id. |
| `loadStock(path, products, stockList)` | T06 | Reads `inventory.csv`, skips invalid lines, unknown products and duplicate (store, product) keys with a warning. |
| `printStoreTable(stock, storeId)` | T07 | Stock table of one store, counts by level, lowest stock and most urgent product. |
| `printCategories(stock, products, storeId)` | T08 | BY CATEGORY table: products and alerts per category, sorted by name. |
| `buildAlerts`, `sortAlerts`, `printAlerts` | T09 | Alerts of one store, sorted by level → stock ascending → `product_id` ascending. |
| `availableElsewhere(stockList, storeId, productId)` | T10 | Other stores where the product is AVAILABLE, e.g. `S002 (13), S003 (8)`. |
| `searchProduct(products, stockList, storeId, productId)` | T11 | `SEARCH` line for one product: not in the catalogue, not stocked, or stock and status. |
| `printChain(stockList)` | T12 | CHAIN SUMMARY: counts by level for every store, stores sorted by id. |
| `exportAlerts(path, alerts)` | T13 | Writes the sorted alerts to a CSV file. |
| `compareAlerts(oldPath, storeId, alerts)` | T14 | Prints the alerts that are new and the alerts that are resolved compared with an old exported file of the same store. |

### Structs

| Struct | Fields | Meaning |
|---|---|---|
| `Product` | `std::string id`, `name`, `category`, `brand`; `long long price` (VND); `double rating` | One line of `products.csv` |
| `StockItem` | `std::string storeId`, `productId`; `int stock` | One line of `inventory.csv` |
| `Alert` | `std::string storeId`, `productId`, `name`; `int stock`; `int level` (1, 2 or 3) | One alert of the chosen store, or one row of an old alert file (T14) |
| `CategoryStat` | `std::string category`; `int products`; `int alerts` | Statistics of one category (T08) |
| `Options` | `std::string dataDir`; `storeId` (default `"S001"`); `productId`; `exportPath`; `comparePath` | Command-line options; an empty string means "not given" |

Data in `main`: `std::vector<Product> products` (sorted by `id` after `sortProducts`), `std::vector<StockItem> stockList` (all stores, in file order) and `std::vector<Alert> alerts` (the chosen store, sorted by `sortAlerts`).

## 4. Input and output

| | File | Notes |
|---|---|---|
| Read | `<data_folder>/products.csv` | Columns `product_id,name,category,brand,price,rating`. Bad lines (wrong column count, invalid price or rating, empty id, duplicate id) are skipped with a warning on `cerr` that gives the line number; the first valid line of a duplicate id is kept. |
| Read | `<data_folder>/inventory.csv` | Columns `store_id,product_id,stock`. Bad lines (wrong column count, empty id, stock that is not a whole number ≥ 0, product not in the catalogue, duplicate store + product) are skipped with a warning; the first valid line of a duplicate key is kept. |
| Read | `<old_file.csv>` given with `--compare` (T14) | A file written earlier by `--export`. Rows of another store, invalid rows, rows whose status does not match the stock, and duplicate keys are skipped with a warning. If the file cannot be opened, an error is printed and the program returns `1`. |
| Write | `<file.csv>` given with `--export` (T13) | Header `store_id,product_id,name,stock,status`, alerts in sorted order, then `Exported N alerts to <file>`. If the file cannot be opened, an error is printed and the program returns `1`. |
| Console | standard output | The report, in this order: store table and summary, BY CATEGORY, CHAIN SUMMARY, ALERTS (with `in stock at`), SEARCH (if a product id is given), COMPARE ALERTS (if `--compare` is given). |
| Console | `cerr` | Warnings for skipped lines, errors for missing files and wrong arguments. |

### What this project does NOT do

Checked against the "Boundary" part of the brief (section 2):

- P1 only answers "what state is the shelf in". It does not compute order quantities and does not decide how much to order or when.
- `in stock at` only lists other stores that still have the product; it does not calculate or suggest transfer quantities.
- Besides the old alert file given with `--compare`, it reads only `products.csv` and `inventory.csv`; the other CSV files in `data/` are not read.
- It never changes the input files and never corrects bad data: invalid lines are skipped and reported.

## 5. Algorithms

| Algorithm | Function | Why |
|---|---|---|
| Selection sort (hand-written, no `std::sort`) | `sortProducts` (T05), `sortCategories` (T08), `sortStores` (T12) | Sorts the catalogue by `id` once after loading (so binary search can be used), the categories by name and the store ids. Simple to write and to trace; with about 40 products and a few stores the O(n²) cost is negligible. |
| Bubble sort with early exit | `sortAlerts` with `comesBefore` (T09), also used by `compareAlerts` (T14) | Sorts alerts by priority level → stock ascending → `product_id` ascending, as the brief requires. Stops when a pass makes no swap. |
| Recursive binary search | `binarySearch`, called by `findProduct` (T05) | The recursive function required by the brief (session 5). Each call halves the range `[low, high]`; base cases: `low > high` returns `-1`, `products[mid].id == id` returns `mid`. Used by `loadStock`, `printCategories`, `buildAlerts` and `searchProduct`. Needs `products` sorted, which is why `main` calls `sortProducts` before `loadStock`. |
| Linear search | `hasDuplicateID` (T04), `findStockItem` (T06), `addCategory` (T08), `availableElsewhere` (T10), `findAlert` (T14) | Lists that are not sorted by the searched key (stock rows, categories, alerts). A linear scan is the simple correct choice for this data size. |

Ids have a fixed format (`P` + 3 digits, `S` + 3 digits), so comparing them as strings gives the same order as comparing the numbers.