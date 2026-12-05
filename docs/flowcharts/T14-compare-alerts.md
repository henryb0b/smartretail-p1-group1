# T14 - Extension `--compare` (`findAlert`, `loadOldAlerts`, `printAlertGroup`, `compareAlerts`)

Reads a previously exported alerts CSV (`store_id,product_id,name,stock,status`), compares it against the current sorted `alerts` vector, and prints newly appeared alerts and resolved alerts. Reports an error to `std::cerr` and returns `false` if the old file cannot be opened.

---

## Input & Output

- **Inputs:**
  - `oldPath` (`const std::string&`): path to the previous `--export` CSV file (`store_id,product_id,name,stock,status`).
  - `currentAlerts` (`const std::vector<Alert>&`): current store's sorted alert list.
  - Helper parameters:
    - `findAlert(alerts, storeId, productId)`: alert vector and key `(storeId, productId)`.
    - `loadOldAlerts(oldPath, oldAlerts)`: file path and output vector `oldAlerts` (`std::vector<Alert>&`).
    - `printAlertGroup(title, alerts)`: section title (`const std::string&`) and alert list (`const std::vector<Alert>&`).
- **Outputs:**
  - `findAlert`: returns index `i` (`int`) if `(storeId, productId)` is found, otherwise `-1`.
  - `loadOldAlerts`: fills `oldAlerts`, prints warnings with line numbers to `std::cerr` for invalid/duplicate rows, returns `true` on success or `false` if `oldPath` cannot be opened.
  - `printAlertGroup`: prints `title (count)` and each formatted alert line including `storeId` (or `  none` when empty) to `std::cout`.
  - `compareAlerts`: prints `COMPARE ALERTS (vs <oldPath>)`, `New alerts`, and sorted `Resolved alerts` to `std::cout`; returns `true` on success or `false` if `oldPath` cannot be opened.

---

![Flowchart findAlert](T14-find-alert.drawio.png)
![Flowchart loadOldAlerts](T14-load-old-alerts.drawio.png)
![Flowchart printAlertGroup](T14-print-alert-group.drawio.png)
![Flowchart compareAlerts](T14-compare-alerts.drawio.png)

---

## Pseudocode

    FUNCTION findAlert(alerts, storeId, productId)
        n = alerts.size()
        i = 0
        WHILE i < n DO
            IF alerts[i].storeId == storeId AND alerts[i].productId == productId THEN
                RETURN i
            END IF
            i = i + 1
        END WHILE
        RETURN -1
    END FUNCTION

    FUNCTION loadOldAlerts(oldPath, oldAlerts)
        OPEN file at oldPath
        IF file is NOT opened THEN
            PRINT "Error: cannot open compare file " + oldPath TO cerr
            RETURN false
        END IF

        oldAlerts.clear()
        lineNum = 1

        IF NOT getline(file, line) THEN    // skip header row
            CLOSE file
            RETURN true
        END IF

        WHILE getline(file, line) DO
            lineNum = lineNum + 1
            cleanLine = trimField(line)
            IF cleanLine.empty() THEN
                CONTINUE
            END IF

            cols = splitLine(cleanLine)
            IF cols.size() != 5 THEN
                PRINT warning with lineNum TO cerr
                CONTINUE
            END IF

            storeId   = trimField(cols[0])
            productId = trimField(cols[1])
            name      = trimField(cols[2])
            stockStr  = trimField(cols[3])
            statusStr = trimField(cols[4])

            IF storeId.empty() OR productId.empty() OR statusStr.empty() THEN
                PRINT warning with lineNum TO cerr
                CONTINUE
            END IF

            okStock = parseStock(stockStr, stockVal)
            IF NOT okStock THEN
                PRINT warning with lineNum TO cerr
                CONTINUE
            END IF

            level = stockLevel(stockVal)
            IF level == 0 THEN
                PRINT warning with lineNum TO cerr
                CONTINUE
            END IF

            IF findAlert(oldAlerts, storeId, productId) != -1 THEN
                PRINT warning with lineNum TO cerr
                CONTINUE
            END IF

            CREATE alert WITH (storeId, productId, name, stockVal, level)
            oldAlerts.push_back(alert)
        END WHILE

        CLOSE file
        RETURN true
    END FUNCTION

    FUNCTION printAlertGroup(title, alerts)
        n = alerts.size()
        PRINT title + " (" + n + "):"

        IF n == 0 THEN
            PRINT "  none"
            RETURN
        END IF

        i = 0
        WHILE i < n DO
            status = statusName(alerts[i].level)
            tag = "[" + status + "]"
            PRINT (i + 1) + ". " + tag + alerts[i].storeId + alerts[i].productId

            IF alerts[i].stock > 0 THEN
                PRINT alerts[i].name + " stock " + alerts[i].stock
            ELSE
                PRINT alerts[i].name
            END IF

            i = i + 1
        END WHILE

        RESET std::cout alignment to std::right
    END FUNCTION

    FUNCTION compareAlerts(oldPath, currentAlerts)
        oldAlerts = empty vector
        ok = loadOldAlerts(oldPath, oldAlerts)
        IF ok == false THEN
            RETURN false
        END IF

        newAlerts = empty vector
        curCount = currentAlerts.size()
        i = 0
        WHILE i < curCount DO
            IF findAlert(oldAlerts, currentAlerts[i].storeId, currentAlerts[i].productId) == -1 THEN
                newAlerts.push_back(currentAlerts[i])
            END IF
            i = i + 1
        END WHILE

        resolvedAlerts = empty vector
        oldCount = oldAlerts.size()
        i = 0
        WHILE i < oldCount DO
            IF findAlert(currentAlerts, oldAlerts[i].storeId, oldAlerts[i].productId) == -1 THEN
                resolvedAlerts.push_back(oldAlerts[i])
            END IF
            i = i + 1
        END WHILE

        sortAlerts(resolvedAlerts)

        PRINT "COMPARE ALERTS (vs " + oldPath + ")"
        printAlertGroup("New alerts", newAlerts)
        printAlertGroup("Resolved alerts", resolvedAlerts)

        RETURN true
    END FUNCTION

---
## Assumptions

- **Unused old `status` column:** `loadOldAlerts` only verifies that the `status` column in the old CSV is non-empty; it does **not** use the old `status` text. Instead, `level` is recomputed directly from the `stock` column via `stockLevel(stockVal)` (and rows with `level == 0`, i.e., `stock >= 6`, are skipped) so priority levels always match the current classification rules.
- **Store ID displayed per alert:** `printAlertGroup` prints `storeId` on every alert line (`[STATUS] S001 P003 ...`) so both same-store and cross-store comparisons (such as comparing `S002` against an `S001` export) clearly identify which store each alert belongs to.
- **Execution order in `main()`:** `compareAlerts` runs **before** `exportAlerts`, so passing the same file to both `--export <file>` and `--compare <file>` compares against the previous snapshot first and then overwrites the file with the current alerts.

---

## Test Cases (`--compare`)

> **Shell note:** The test commands below use POSIX syntax (`printf`, `: >`, and `/tmp/`), which run in **macOS Terminal, Linux, Git Bash, or MSYS2** (not directly in Windows PowerShell). Build first with `g++ -std=c++17 -Wall -Wextra src/main.cpp -o bin/p1`.

| ID | Scenario | Input (command) | Expected | Actual | Pass/Fail |
| :--- | :--- | :--- | :--- | :--- | :--- |
| T14-1 | Same file for `--export` and `--compare` (old file has 2 alerts: `P003`, `P006`) | `printf "store_id,product_id,name,stock,status\nS001,P003,Nike Vomero 18,0,OUT OF STOCK\nS001,P006,Adidas Duramo SL,1,CRITICAL\n" > /tmp/t14_old.csv && bin/p1 data/full S001 --export /tmp/t14_old.csv --compare /tmp/t14_old.csv` | `New alerts (12)` (all `S001` alerts except `P003`, `P006`), `Resolved alerts (0): none`; `/tmp/t14_old.csv` then overwritten with 14 current alerts | `New alerts (12)`: `1. [OUT OF STOCK] S001 P017 ...` through `12. [LOW STOCK] S001 P040 ... stock 5`; `Resolved alerts (0): none` | Pass |
| T14-2 | Identical alert list (compare against file just exported in T14-1) | `bin/p1 data/full S001 --compare /tmp/t14_old.csv` | `New alerts (0): none`, `Resolved alerts (0): none` | `New alerts (0): none`; `Resolved alerts (0): none` | Pass |
| T14-3 | Cross-store compare (`S002` vs `S001` export file) | `bin/p1 data/full S002 --compare /tmp/t14_old.csv` | `New alerts (14)` (all `S002` alerts with `S002` printed), `Resolved alerts (14)` (all `S001` alerts with `S001` printed, sorted) | `New alerts (14)` (`1. [OUT OF STOCK] S002 P026 ...`); `Resolved alerts (14)` (`1. [OUT OF STOCK] S001 P003 ...`) | Pass |
| T14-4 | Dirty old CSV (wrong column count, negative stock, `stock >= 6`, duplicate key) | `printf "store_id,product_id,name,stock,status\nbad,row\nS001,P001,Nike Pegasus 41,-2,OUT OF STOCK\nS001,P005,Asics Nimbus 26,10,AVAILABLE\nS001,P003,Nike Vomero 18,0,OUT OF STOCK\nS001,P003,Nike Vomero 18,0,OUT OF STOCK\nS001,P001,Nike Pegasus 41,2,CRITICAL\n" > /tmp/t14_dirty.csv && bin/p1 data/sample S001 --compare /tmp/t14_dirty.csv` | 4 warnings with line numbers on `stderr` (lines 2, 3, 4, 6), bad rows skipped, `New alerts (5)`, `Resolved alerts (1)` (`S001 P001`) | 4 warnings (`line 2, 3, 4, 6`) printed to `stderr`; `New alerts (5)` (`S001 P006..P004`); `Resolved alerts (1)` (`1. [CRITICAL] S001 P001 Nike Pegasus 41 stock 2`) | Pass |
| T14-5 | Empty old CSV (0 bytes) | `: > /tmp/t14_empty.csv && bin/p1 data/sample S001 --compare /tmp/t14_empty.csv` | `New alerts (6)` (all sample alerts with `S001`), `Resolved alerts (0): none`, no crash | `New alerts (6)` (`1. [OUT OF STOCK] S001 P003 ...` .. `6. [LOW STOCK] S001 P004 ...`); `Resolved alerts (0): none` | Pass |
| T14-6 | Missing / unreadable compare file | `bin/p1 data/sample S001 --compare /tmp/nope.csv` | Clear error printed to `stderr`, exit code `1`, no crash | `Error: cannot open compare file /tmp/nope.csv`, exit code `1` | Pass |