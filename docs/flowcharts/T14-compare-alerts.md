# T14 - Extension `--compare` (`findAlert`, `loadOldAlerts`, `printAlertGroup`, `compareAlerts`)

Reads a previously exported alerts CSV (`store_id,product_id,name,stock,status`) for the target store, compares it against the current sorted `alerts` vector, and prints newly appeared alerts and resolved alerts. Reports an error to `std::cerr` and returns `false` if the old file cannot be opened.

---

## Input & Output

- **Inputs:**
  - `oldPath` (`const std::string&`): path to the previous `--export` CSV file (`store_id,product_id,name,stock,status`).
  - `storeId` (`const std::string&`): target store ID currently being checked (`opt.storeId`).
  - `currentAlerts` (`const std::vector<Alert>&`): current store's sorted alert list.
  - Helper parameters:
    - `findAlert(alerts, storeId, productId)`: alert vector and key `(storeId, productId)`.
    - `loadOldAlerts(oldPath, targetStoreId, oldAlerts)`: file path, target store ID, and output vector `oldAlerts` (`std::vector<Alert>&`).
    - `printAlertGroup(title, alerts)`: section title (`const std::string&`) and alert list (`const std::vector<Alert>&`).
- **Outputs:**
  - `findAlert`: returns index `i` (`int`) if `(storeId, productId)` is found, otherwise `-1`.
  - `loadOldAlerts`: fills `oldAlerts` with valid rows for `targetStoreId`, prints warnings with line numbers to `std::cerr` for rows from other stores, invalid/mismatched-status rows, or duplicate keys, and returns `true` on success or `false` if `oldPath` cannot be opened.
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

    FUNCTION loadOldAlerts(oldPath, targetStoreId, oldAlerts)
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

            IF storeId != targetStoreId THEN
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

            expectedStatus = statusName(level)
            IF statusStr != expectedStatus THEN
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

    FUNCTION compareAlerts(oldPath, storeId, currentAlerts)
        oldAlerts = empty vector
        ok = loadOldAlerts(oldPath, storeId, oldAlerts)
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
## Assumptions & Limitations

- **Same-store filtering:** `--compare` compares two runs of the same store (`opt.storeId`). Any row in the old CSV whose `store_id` differs from the store currently being checked is skipped with a warning printed to `std::cerr` so alerts from another store are never reported as `Resolved alerts`.
- **Status validation:** `loadOldAlerts` validates that `status` in each old CSV row matches `statusName(stockLevel(stock))`. Rows with an invalid or mismatched `status` (e.g., `BANANA` or `stock = 0` with `LOW STOCK`) are skipped with a warning to `std::cerr`.
- **Scope — alert appearance/resolution only:** Per P1 section 7, `--compare` reports newly appeared alerts (`New alerts`) and alerts that are no longer active (`Resolved alerts`). Severity changes for a product that remains in alert state in both runs (for example, `LOW STOCK` changing to `OUT OF STOCK`) are not reported as a separate `Changed` group.
- **Ordering:** `newAlerts` preserves the sorted priority order of `currentAlerts` without needing an extra sort call; `resolvedAlerts` is sorted via `sortAlerts` because old CSV rows are not assumed to be ordered.
- **Execution order in `main()`:** `compareAlerts` runs **before** `exportAlerts`, so passing the same file to both `--export <file>` and `--compare <file>` compares against the previous snapshot first and then overwrites the file with the current alerts.

---

## Test Cases (`--compare`)

> **Shell note:** The commands below use POSIX syntax (`printf`, `: >`, `/tmp/`), which run in **macOS Terminal, Linux, Git Bash, or MSYS2** (not directly in Windows PowerShell). Build first with `g++ -std=c++17 -Wall -Wextra src/main.cpp -o bin/p1`.

| ID | Scenario | Input (command) | Expected | Actual | Pass/Fail |
| :--- | :--- | :--- | :--- | :--- | :--- |
| T14-1 | Same-store diff (`S001`: `P003` is new, `P001` resolved) | `printf "store_id,product_id,name,stock,status\nS001,P001,Nike Pegasus 41,0,OUT OF STOCK\nS001,P006,Adidas Duramo SL,1,CRITICAL\nS001,P002,Adidas Ultraboost 5,2,CRITICAL\nS001,P008,Nike Air Max 270,3,LOW STOCK\nS001,P007,Puma Velocity Nitro,4,LOW STOCK\nS001,P004,New Balance 1080,5,LOW STOCK\n" > /tmp/t14_s1_prev.csv && bin/p1 data/sample S001 --compare /tmp/t14_s1_prev.csv` | `New alerts (1)`: `S001 P003`; `Resolved alerts (1)`: `S001 P001` | `New alerts (1)`: `1. [OUT OF STOCK] S001 P003 Nike Vomero 18`; `Resolved alerts (1)`: `1. [OUT OF STOCK] S001 P001 Nike Pegasus 41` | Pass |
| T14-2 | Same file for `--export` and `--compare` (`S001` old file has 2 alerts: `P003`, `P006`) | `printf "store_id,product_id,name,stock,status\nS001,P003,Nike Vomero 18,0,OUT OF STOCK\nS001,P006,Adidas Duramo SL,1,CRITICAL\n" > /tmp/t14_old.csv && bin/p1 data/full S001 --export /tmp/t14_old.csv --compare /tmp/t14_old.csv` | `New alerts (12)` (`S001 P017..P040`), `Resolved alerts (0): none`; `/tmp/t14_old.csv` overwritten with 14 current alerts | `New alerts (12)` (`S001 P017`..`P040`), `Resolved alerts (0): none`; `Exported 14 alerts to /tmp/t14_old.csv` | Pass |
| T14-3 | Identical alert list (re-run on file just exported in T14-2) | `bin/p1 data/full S001 --compare /tmp/t14_old.csv` | `New alerts (0): none`, `Resolved alerts (0): none` | `New alerts (0): none`; `Resolved alerts (0): none` | Pass |
| T14-4 | Wrong store in old CSV (`S002` checked against `S001` export file) | `bin/p1 data/full S002 --compare /tmp/t14_old.csv` | Warnings on `stderr` skipping `S001` rows (`store_id 'S001' does not match store 'S002'`); `New alerts (14)` (`S002`), `Resolved alerts (0): none` | 14 warnings (`compare line 2..15`) skipping `S001` rows; `New alerts (14)` (`S002 P026`..`P016`); `Resolved alerts (0): none` | Pass |
| T14-5 | Dirty old CSV (bad column count, negative stock, `stock >= 6`, invalid status `BANANA`, mismatched status, duplicate) | `printf "store_id,product_id,name,stock,status\nbad,row\nS001,P001,Nike Pegasus 41,-2,OUT OF STOCK\nS001,P005,Asics Nimbus 26,10,AVAILABLE\nS001,P001,Nike Pegasus 41,0,BANANA\nS001,P004,New Balance 1080,5,CRITICAL\nS001,P003,Nike Vomero 18,0,OUT OF STOCK\nS001,P003,Nike Vomero 18,0,OUT OF STOCK\nS001,P001,Nike Pegasus 41,2,CRITICAL\n" > /tmp/t14_dirty.csv && bin/p1 data/sample S001 --compare /tmp/t14_dirty.csv` | 6 warnings with line numbers on `stderr` (lines 2, 3, 4, 5, 6, 8), bad rows skipped, `New alerts (5)`, `Resolved alerts (1)` (`S001 P001`) | 6 warnings (`compare line 2, 3, 4, 5, 6, 8`) on `stderr` including `BANANA` and mismatched `CRITICAL`; `New alerts (5)` (`S001 P006`..`P004`); `Resolved alerts (1)` (`S001 P001 stock 2`) | Pass |
| T14-6 | Empty old CSV (0 bytes) and missing file | `: > /tmp/t14_empty.csv && bin/p1 data/sample S001 --compare /tmp/t14_empty.csv` and `bin/p1 data/sample S001 --compare /tmp/nope.csv` | Empty: `New alerts (6)`, `Resolved alerts (0): none`. Missing: `Error: cannot open compare file /tmp/nope.csv`, exit code `1` | Empty: `New alerts (6)` (`S001 P003`..`P004`), `Resolved alerts (0): none`. Missing: `Error: cannot open compare file /tmp/nope.csv`, `Exit code: 1` | Pass |