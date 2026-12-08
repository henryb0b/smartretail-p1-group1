# SmartRetail P1 – Group 1

## Project Overview

SmartRetail P1 (Smart Shelf Monitor) is a C++17 group project that monitors retail inventory, identifies low-stock products, and generates inventory alerts across multiple stores.

- Course: Fundamentals of Programming (C++), UEH ISB
- Lecturer: Lê Văn Thể
- Group: F01-G01, topic P1 – Smart Shelf Monitor
- Design: [`docs/architecture.md`](docs/architecture.md)

## Problem

| | Description |
|---|---|
| Input | `products.csv` (`product_id,name,category,brand,price,rating`) and `inventory.csv` (`store_id,product_id,stock`) in the data folder; command-line arguments `<data_folder> [store_id] [product_id] [--export <file.csv>] [--compare <old_file.csv>]` (default store: `S001`) |
| Processing | Read both files into vectors of structs, skipping bad lines with a warning (inventory lines whose product is not in `products.csv` are also skipped); sort the catalogue and find products with recursive binary search; classify each stock quantity with the core function `stockLevel` (0 = OUT OF STOCK, 1–2 = CRITICAL, 3–5 = LOW STOCK, > 5 = AVAILABLE, no alert); build and sort the alerts of the chosen store; check other stores for alerted products; compute category and chain statistics; search one product |
| Output | Console report: store stock table and summary by level, category statistics, sorted alerts with availability at other stores, product search result, chain summary; warnings and errors on `cerr` with the line number; an alert CSV file with `--export`; the differences from an old alert file with `--compare`; exit code `0` (success) or `1` (wrong arguments or a file cannot be opened) |

## Assumptions and Limitations

- The first line of each CSV file is a header; fields are separated by commas and contain no quoted commas.
- Windows line endings (`\r\n`) are accepted in both files. In `inventory.csv`, spaces around fields are ignored and blank lines are skipped. In `products.csv`, fields are read as they are, so a field with spaces or a blank line is reported as an invalid line.
- Product ids have the form `P` + 3 digits and store ids `S` + 3 digits, so comparing them as strings gives the right order for sorting and binary search.
- `price` is a non-negative integer in VND; `rating` is between 0.0 and 5.0; `stock` is a whole number from 0 to 2,147,483,647. Negative, decimal, signed (`+3`), text or empty values make the line invalid.
- When a product id or a (store, product) pair appears twice, the first valid line is kept and the later one is skipped with a warning.
- Sorting and searching are written by hand (selection sort, bubble sort, recursive binary search); the data is small, so O(n²) sorting is fast enough.
- `--compare` scope (T14): `--compare <old_file.csv>` compares alerts for the same store (`opt.storeId`), skipping rows from other stores or rows whose `status` does not match `stock` with warnings to `std::cerr`. Per the project brief, it reports only newly appeared alerts (`New alerts`) and resolved alerts (`Resolved alerts`); severity changes for an item that remains in alert state in both runs (e.g., `LOW STOCK` to `OUT OF STOCK`) are not tracked as a separate category.

## What this project does NOT do

- Boundary from the brief: P1 only answers "what state is the shelf in". It does not compute order quantities and does not decide how much to order or when.
- `in stock at` only lists other stores that have the product; it does not calculate or suggest transfer quantities.
- Besides the old alert file given with `--compare`, it reads only `products.csv` and `inventory.csv`; the other CSV files in `data/` are not read.
- It never changes the input files; `--export` only writes a new file.
- It does not fix or guess bad data: invalid lines are skipped and reported, never corrected.
- No database, GUI or network access; the program reads the files once and prints a report.
- It uses only the course toolbox (sessions 1–7): no classes, pointers, `new`/`delete`, `map`/`set`, exceptions, templates, lambdas or `std::sort`.

## Team Members

| Member | GitHub Username | Role |
|---|---|---|
| Bui Viet Hoang | henryb0b | Team Leader |
| Nguyen Van Viet Thong | vthonq | Member |
| Phan Nhat Thao Tram | thaotram72 | Member |

## Project Structure

- `src/` – C++ source code
- `data/sample/` – Sample dataset
- `data/full/` – Full dataset
- `data/edge/` – Edge-case datasets
- `docs/` – Project documentation
- `docs/architecture.md` – Program design (flowchart, functions, structs, data, algorithms)
- `docs/images/` – Main flowchart.
- `docs/flowcharts/` – Flowcharts
- `tests/` – Test cases
- `bin/` – Compiled programs (not committed)
- `.github/` – Pull Request templates

## Requirements

- C++17
- Git and GitHub
- VS Code or another C++ editor
- C++ compiler (g++ or compatible Clang)

## Build Instructions

Run from the repository root:

```bash
mkdir -p bin
g++ -std=c++17 -Wall -Wextra src/main.cpp -o bin/p1
```

## Run Instructions

```bash
./bin/p1 <data_folder> [store_id] [product_id] [--export <file.csv>] [--compare <old_file.csv>]
./bin/p1 data/sample S001 P003
```
More examples:

```bash
./bin/p1 data/full S002                                  # another store
./bin/p1 data/full S001 --export bin/alerts.csv          # also write the alerts to a CSV file
./bin/p1 data/sample S001 --compare bin/alerts.csv       # compare with an old alert file of the same store
```

The program prints the store table and summary, BY CATEGORY, CHAIN SUMMARY, the sorted ALERTS with `in stock at`, the SEARCH line (when a product id is given) and COMPARE ALERTS (with `--compare`). Warnings and errors go to `cerr`. Exit code `0` = success, `1` = wrong arguments or a file that cannot be opened. All test commands are in [`tests/test_cases.md`](tests/test_cases.md); the design is in [`docs/architecture.md`](docs/architecture.md).


## Git Workflow

1. Update the main branch using `git pull`.
2. Create a feature branch for each task.
3. Implement the assigned task.
4. Add a flowchart + pseudocode for coding tasks in `docs/flowcharts/`.
5. Build and test the program.
6. Commit changes with a meaningful message.
7. Push the feature branch to GitHub.
8. Create a Pull Request.
9. Request review from the assigned reviewer.
10. Merge only after approval, then delete the branch

Do not commit directly to `main`.

## Task Assignment table

| ID | Task | Function / file | Assignee | Reviewer | Flowchart | PR |
|---|---|---|---|---|---|---|
| T01 | Repo skeleton | .gitignore, PR template, README | Hoang (henryb0b) | Tram (thaotram72) | not needed | [#1](https://github.com/henryb0b/smartretail-p1-group1/pull/1) |
| T02 | main.cpp skeleton, structs, CLI args | Product, StockItem, Alert, CategoryStat, parseArgs, main | Hoang (henryb0b) | Thong (vthonq) | yes | [#2](https://github.com/henryb0b/smartretail-p1-group1/pull/2), [#25](https://github.com/henryb0b/smartretail-p1-group1/pull/25) (fix) |
| T03 | Stock classification (core) | Core function stockLevel, statusName | Thong (vthonq) | Hoang (henryb0b) | yes | [#3](https://github.com/henryb0b/smartretail-p1-group1/pull/3), [#7](https://github.com/henryb0b/smartretail-p1-group1/pull/7) (fix) |
| T04 | Read products.csv | splitLine, isInteger, loadProducts | Tram (thaotram72) | Thong (vthonq) | yes | [#5](https://github.com/henryb0b/smartretail-p1-group1/pull/5), [#8](https://github.com/henryb0b/smartretail-p1-group1/pull/8) (fix) |
| T05 | Sort catalogue + recursive binary search | sortProducts, findProduct, binarySearch | Hoang (henryb0b) | Tram (thaotram72) | yes | [#9](https://github.com/henryb0b/smartretail-p1-group1/pull/9) |
| T06 | Read inventory.csv | loadStock | Tram (thaotram72) | Hoang (henryb0b) | yes | [#10](https://github.com/henryb0b/smartretail-p1-group1/pull/10) |
| T07 | Store table + summary | printStoreTable, countByLevel | Thong (vthonq) | Tram (thaotram72) | yes | [#12](https://github.com/henryb0b/smartretail-p1-group1/pull/12) |
| T08 | Category statistics | addCategory, sortCategories, printCategories | Thong (vthonq) | Hoang (henryb0b) | yes | [#14](https://github.com/henryb0b/smartretail-p1-group1/pull/14) |
| T09 | Build and sort alerts | buildAlerts, sortAlerts, comesBefore, printAlerts | Tram (thaotram72) | Thong (vthonq) | yes | [#15](https://github.com/henryb0b/smartretail-p1-group1/pull/15) |
| T10 | In stock at other stores | availableElsewhere | Hoang (henryb0b) | Thong (vthonq) | yes | [#17](https://github.com/henryb0b/smartretail-p1-group1/pull/17) |
| T11 | Search one product | searchProduct | Hoang (henryb0b) | Tram (thaotram72) | yes | [#18](https://github.com/henryb0b/smartretail-p1-group1/pull/18) |
| T12 | Chain summary | sortStores, collectStores, printChain | Tram (thaotram72) | Hoang (henryb0b) | yes | [#19](https://github.com/henryb0b/smartretail-p1-group1/pull/19) |
| T13 | Export alerts | exportAlerts | Hoang (henryb0b) | Thong (vthonq) | yes | [#20](https://github.com/henryb0b/smartretail-p1-group1/pull/20) |
| T14 | Extension --compare | compareAlerts, findAlert, loadOldAlerts, printAlertGroup | Tram (thaotram72) | Hoang (henryb0b) | yes | [#21](https://github.com/henryb0b/smartretail-p1-group1/pull/21), [#24](https://github.com/henryb0b/smartretail-p1-group1/pull/24) (fix) |
| T15 | Architecture + README fixes after M1; `main` loads the CSV files (M2) | docs/architecture.md, README.md, main | Hoang (henryb0b) | Tram (thaotram72) | not needed | [#11](https://github.com/henryb0b/smartretail-p1-group1/pull/11) |
| T16 | Test cases | tests/test_cases.md | Thong (vthonq) | Tram (thaotram72) | not needed | [#16](https://github.com/henryb0b/smartretail-p1-group1/pull/16), [#23](https://github.com/henryb0b/smartretail-p1-group1/pull/23) |
| T17 | Slides | docs/slides.pdf | Tram (thaotram72) | Thong (vthonq) | not needed | [#26](https://github.com/henryb0b/smartretail-p1-group1/pull/26) |
| T18 | Final README, architecture and main flowchart + tag final | README.md, docs/architecture.md, docs/images/main-flow.drawio.png | Hoang (henryb0b) | Thong (vthonq) | not needed | [#27](https://github.com/henryb0b/smartretail-p1-group1/pull/27) |
| T19 | M1 coordination: task table, PR template, folders | README.md, .github, tests/, docs/images/ | Hoang (henryb0b) | Tram (thaotram72) | not needed | 	[#4](https://github.com/henryb0b/smartretail-p1-group1/pull/4) |

## AI Tools Declaration

AI use is declared in each Pull Request ("AI tools / references") and summarised here. Every member reads, builds and tests the code of their own task and can explain it.

| Task | Member | AI tool | Used for |
|---|---|---|---|
| T01 | Hoang | ChatGPT | Explained how to create the repo, branch protection, `.gitignore` and the PR template |
| T02 | Hoang | ChatGPT, Claude | ChatGPT: Git and PR steps. Claude: suggested the structs, `parseArgs` and `main`, the flowchart and the pseudocode |
| T03 | Thong | Gemini | Read files, flowchart drawing support `stockLevel` and write PR. |
| T04 | Tram | Gemini | Read files; support code in `loadProducts` and flowcharts; cross-reference flowcharts, pseudocode, and code; write PRs | 
| T05 | Hoang | Claude | Drafted sortProducts, binarySearch, findProduct, and pseudocode |
| T06 | Tram | Gemini | Read files; support code and flowcharts in `loadStock`; cross-reference flowcharts, pseudocode, and code; write PRs | 
| T07 | Thong | Gemini | Drafted `printStoreTable` and `countByLevel`, verified edge cases, drew flowcharts, and wrote pseudocode/PR |
| T08 | Thong | Claude | Drafted `addCategory`, `sortCategories`, `printCategories`; generated the draw.io flowchart and exported the PNG; wrote the pseudocode, test table and PR; cross-checked the category counts on `data/full`; applied the review fixes |
| T09 | Tram | Gemini, ChatGPT | Gemini: Drafted `comesBefore`, `buildAlerts`, `sortAlerts`, and `printAlerts`, flowcharts, pseudocode, and PR description; ChatGPT: Reviewed the logic |
| T10 | Hoang | Claude | Drafted `availableElsewhere` and the `in stock at` part of `printAlerts` |
| T11 | Hoang | Claude | Drafted `searchProduct` (reuses `findProduct`, `findStockItem`, `stockLevel`, `statusName`), and pseudocode |
| T12 | Tram | Gemini | Gemini: Drafted `sortStores`, `collectStores`, and `printChain`, flowcharts, pseudocode, test table and PR description |
| T13 | Hoang | Claude | Drafted `exportAlerts` and the `--export` call in `main`, pseudocode and PR |
| T14 | Tram | Gemini | Drafted and updated `findAlert`, `loadOldAlerts` (with store filtering and status validation), `printAlertGroup`, and `compareAlerts`, along with flowcharts, pseudocode, test cases, and PR descriptions; reviewed, compiled with `-Wall -Wextra`, and tested manually. |
| T15 | Hoang | Claude | Drafted `docs/architecture.md`; wrote the code in `main` that calls `loadProducts`, `sortProducts`, `loadStock` |
| T16 | Thong | Claude | Found the boundary, duplicate, invalid and unknown-product lines in `data/full` and `data/edge`; explained each test case (I worked out the Expected values with it); drafted `tests/test_cases.md` (TC01–TC11), ran the tests to fill Actual and drafted the PRs |
| T17 | Tram | Gemini | Checked `docs/slides.pdf` content against the submission checklist, verified flowchart symbols, test numbers, wording/typos, and drafted the PR description |
| T18 | Hoang | Claude | Updated `docs/architecture.md` (call tree, function table, I/O, algorithms) and the main flowchart from the final `main`; updated the README |
| T19 | Hoang | Claude | Suggested the task table layout and the README sections | 

References: P1 brief and submission guide (lecturer), class examples for sessions 2–6 (code style, selection/bubble sort, binary search), draw.io for flowcharts.

## Project Status

| Milestone | Deadline | Requirements | Status |
|---|---|---|---|
| M1 – Team setup | Sat 21/11, 23:59 | Public repo, locked `main`, invitations, Google Sheet, repo skeleton + PR template, task assignment table (core function owner) | Done |
| M2 – Struct + flowchart | Thu 03/12, 23:59 | Read CSV files into vectors of structs, skip bad lines with warnings; core function flowchart + pseudocode; draft `docs/architecture.md`; each member ≥ 1 merged code PR | Done |
| M3 – Sample correct | Sun 06/12, 23:59 | `data/sample` matches expected output (TC01); `tests/test_cases.md` TC01–TC07 with Expected; each member ≥ 2 merged code PRs | Done |
| FINAL – Tag `final` | Wed 09/12, 23:59 | Tag `final` on `main`; all 4 products; Actual column filled; `docs/slides.pdf` | In progress: T18 (this README, architecture, tag) |
| REPORT – Presentation & cross viva | TBA (in class) | 5–10 min presentation + demo on `data/full`; cross viva | – |

- Done: T01 (#1), T02 (#2, #25 fix), T03 (#3, #7 fix), T19 (#4), T04 (#5, #8 fix), T05 (#9), T06 (#10), T15 (#11), T07 (#12), T08 (#14), T09 (#15), T16 (#16, #23), T10 (#17), T11 (#18), T12 (#19), T13 (#20), T14 (#21, #24 fix), T17 (#26)
- Next (FINAL): T18 final README + tag `final`