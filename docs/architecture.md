# Architecture – SmartRetail P1 (Smart Shelf Monitor)

Draft for M2. It describes the program as it is in `src/main.cpp` now (reading and checking the data) and marks the report part that is planned for M3. All function and struct names below are the names used in the code.

Task flowcharts: see [`docs/flowcharts/`](flowcharts/).

## 1. Overall program flow

`main` reads the command-line arguments, loads `products.csv`, sorts the catalogue, loads `inventory.csv`, then (from M3) builds and prints the report. If the arguments are wrong or a file cannot be opened, the program prints an error on `cerr` and returns `1`.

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
    PRINT "Loaded " + products.size() + " products, " + stockList.size() + " stock rows"
    PRINT the options (temporary check of T02)
    // M3 (planned): build and print the report (T07–T13)
    RETURN 0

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

## 3. Functions and data

### Call tree

Each function calls the functions indented under it. The branch `report (planned for M3)` lists functions from the task table that are not written yet.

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
└── report (planned for M3)
    ├── printStoreTable, countByLevel (T07)  → uses stockLevel, statusName (T03)
    ├── addCategory, printCategories  (T08)
    ├── buildAlerts, sortAlerts, comesBefore (T09, bubble sort)
    ├── availableElsewhere            (T10)
    ├── searchProduct                 (T11)  → uses findProduct
    ├── printChain                    (T12)
    ├── exportAlerts                  (T13)
    └── compareAlerts                 (T14, extension)
```

### Structs

| Struct | Fields | Meaning |
|---|---|---|
| `Product` | `std::string id`, `name`, `category`, `brand`; `long long price` (VND); `double rating` | One line of `products.csv` |
| `StockItem` | `std::string storeId`, `productId`; `int stock` | One line of `inventory.csv` |
| `Alert` | `std::string storeId`, `productId`, `name`; `int stock`; `int level` (1, 2 or 3) | One alert of the chosen store (used from M3) |
| `CategoryStat` | `std::string category`; `int products`; `int alerts` | Statistics of one category (used from M3) |
| `Options` | `std::string dataDir`; `storeId` (default `"S001"`); `productId`; `exportPath`; `comparePath` | Command-line options; an empty string means "not given" |

Data in `main`: `std::vector<Product> products` (sorted by `id` after `sortProducts`) and `std::vector<StockItem> stockList` (all stores, in file order).

## 4. Input and output

| | File | Notes |
|---|---|---|
| Read | `<data_folder>/products.csv` | Columns `product_id,name,category,brand,price,rating`. Bad lines (wrong column count, invalid price or rating, empty id, duplicate id) are skipped with a warning on `cerr` that gives the line number; the first valid line of a duplicate id is kept. |
| Read | `<data_folder>/inventory.csv` | Columns `store_id,product_id,stock`. Bad lines (wrong column count, empty id, stock that is not a whole number ≥ 0, product not in the catalogue, duplicate store + product) are skipped with a warning; the first valid line of a duplicate key is kept. |
| Write | `<file.csv>` given with `--export` (planned, T13) | Header `store_id,product_id,name,stock,status`, alerts in sorted order. If the file cannot be opened, an error is printed. |
| Console | standard output | M2: `Loaded X products, Y stock rows`. M3: the full report (store table, category statistics, alerts, product search, chain summary). |
| Console | `cerr` | Warnings for skipped lines, errors for missing files and wrong arguments. |

### What this project does NOT do

Checked against the "Boundary" part of the brief (section 2):

- P1 only answers "what state is the shelf in". It does not compute order quantities and does not decide how much to order or when.
- `in stock at` only lists other stores that still have the product; it does not calculate or suggest transfer quantities.
- It reads only `products.csv` and `inventory.csv`; the other CSV files in `data/` are not read.
- It never changes the input files and never corrects bad data: invalid lines are skipped and reported.

## 5. Algorithms

| Algorithm | Function | Why |
|---|---|---|
| Selection sort (hand-written, no `std::sort`) | `sortProducts` (T05) | Sorts the catalogue by `id` once after loading, so binary search can be used. Simple to write and to trace; with about 40 products the O(n²) cost is negligible. |
| Recursive binary search | `binarySearch`, called by `findProduct` (T05) | The recursive function required by the brief (session 5). Each call halves the range `[low, high]`; base cases: `low > high` returns `-1`, `products[mid].id == id` returns `mid`. Used by `loadStock` to check that a product exists, and later by `searchProduct`. Needs `products` sorted, which is why `main` calls `sortProducts` before `loadStock`. |
| Linear search | `hasDuplicateID` (T04), `findStockItem` (T06) | Finds duplicates while loading. The lists are still being built (not sorted yet), so a linear scan is the simple correct choice. |
| Bubble sort (planned) | `sortAlerts` with `comesBefore` (T09) | Sorts alerts by priority level → stock ascending → `product_id` ascending, as the brief requires. |

Ids have a fixed format (`P` + 3 digits, `S` + 3 digits), so comparing them as strings gives the same order as comparing the numbers.
