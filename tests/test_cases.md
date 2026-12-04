# Test cases – P1 Smart Shelf Monitor

- **Expected** is written from the brief (section 6 sample output, section 7 required tests) and from the data files, not from running the program.
- **Actual** is copied from a real run of the finished program before the `final` tag, and **Pass/Fail** compares the two.
- Build first: `g++ -std=c++17 -Wall -Wextra src/main.cpp -o bin/p1`. Run every command from the repository root.

TC01–TC07 are the 7 test types in the submission guide (section 4.1). TC08–TC10 are the other situations in section 7 of the brief.

| ID | Scenario | Input (command) | Expected | Actual | Pass/Fail |
|---|---|---|---|---|---|
| TC01 | Normal: `data/sample` matches the sample output (brief section 6) | `./bin/p1 data/sample S001 P003` | Same numbers and order as brief section 6: table P001–P008 (8, 2, 0, 5, 12, 1, 4, 3); Summary Out 1, Critical 2, Low 3, Available 2; `Lowest stock : P003 (0)`; `Most urgent : P003`; BY CATEGORY `Running Shoes 6 4`, `Sneakers 2 2`; CHAIN SUMMARY `S001 1 2 3 2`; 6 alerts in order P003, P006, P002, P008, P007, P004; `SEARCH P003: P003 Nike Vomero 18 \| stock 0 \| OUT OF STOCK` | | |
| TC02 | Boundary: stock exactly 0, 1, 2, 3, 5, 6 (brief TC02) | `./bin/p1 data/full S001` | P003 (0) OUT OF STOCK; P006 (1) CRITICAL; P002 (2) CRITICAL; P008 (3) LOW STOCK; P004 (5) LOW STOCK; P026 (6) AVAILABLE and not in the alert list | | |
| TC03 | Not found: search a product id that does not exist (brief TC07) | `./bin/p1 data/full S001 P999` | Report is printed as normal; the search part says P999 is not found; no crash, exit code 0 | | |
| TC04 | Invalid values: negative stock, bad product lines, `edge/dirty` (brief TC04) | `./bin/p1 data/full S003` and `./bin/p1 data/edge/dirty` | **full:** warning with the line number for `products.csv` lines 42 (price -100000), 43 (missing fields), 44 (duplicate P005), 45 (rating 5.6) and `inventory.csv` line 123 (stock -2); those lines are skipped, S003 shows P010 with stock 37, program continues. **dirty:** warnings for `products.csv` lines 3 (empty price), 4 (price -5) and `inventory.csv` lines 2 (stock -1), 3 (stock `abc`); only `S001,P001,4` is kept, so S001 shows P001 (4) LOW STOCK and BY CATEGORY `Running Shoes 1 1` | | |
| TC05 | Empty dataset (brief TC05) | `./bin/p1 data/edge/empty` | No crash, exit code 0; 0 products and 0 stock rows loaded; all Summary counts 0; `Lowest stock : none`; `Most urgent : none`; BY CATEGORY `none`; 0 alerts | | |
| TC06 | Divide by zero: P1 computes no division, so this tests the "0 items" case instead (a store with no rows) | `./bin/p1 data/full S999` | No crash, exit code 0; table has no rows; all Summary counts 0; `Lowest stock : none`; `Most urgent : none`; BY CATEGORY `none`; 0 alerts | | |
| TC07 | Project trap: `in stock at` boundary 6 (brief TC02) | `./bin/p1 data/full S002` | P026 (stock 0, OUT OF STOCK) shows `in stock at: S001 (6)`; S003 (stock 1) is not listed | | |
| TC08 | Duplicate key S001,P004 (brief TC03) | `./bin/p1 data/full S001` | Warning for `inventory.csv` line 124 (`S001,P004,9`), line skipped; P004 keeps stock 5 from line 5 (LOW STOCK) and appears only once in the table and the alerts | | |
| TC09 | Stock for a product not in the catalogue, S002,P999 (brief TC06) | `./bin/p1 data/full S002` | Warning for `inventory.csv` line 122 (P999 not in `products.csv`), line skipped; P999 is not in the table, the counts or the alerts; program continues | | |
| TC10 | `--export` to a valid file and to a path that cannot be written (brief TC08) | `./bin/p1 data/full S001 --export alerts.csv` and `./bin/p1 data/full S001 --export nofolder/alerts.csv` | Valid path: `alerts.csv` has the header `store_id,product_id,name,stock,status` and 14 lines (3 OUT + 5 CRITICAL + 6 LOW), in the same order as the ALERTS list. Bad path: an error message on `cerr`, no crash | | |
