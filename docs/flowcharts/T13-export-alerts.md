# T13 – exportAlerts(path, alerts)

Input: `path` (the file name given with `--export`), `alerts` (the alert list after `sortAlerts`, highest priority first). The parameter order follows the brief (section 5: `exportAlerts(path, alerts)`).
Output: `true` when the CSV file was written; `false` when the file cannot be opened (an error is printed on `cerr`).

Brief (section 5): "With `--export <file.csv>`, write the alert list (in the sorted order) to CSV with header `store_id,product_id,name,stock,status`. If the file cannot be opened, report an error." TC08 checks a valid file (header + the right number of alert lines) and a path that cannot be written (error).

`main` calls it only when `--export` is given (`opt.exportPath != ""`), after the report is printed; if it returns `false`, `main` returns 1.

![Flowchart exportAlerts](T13-export-alerts.drawio.png)

## Pseudocode

    START exportAlerts(path, alerts)
        OPEN file at path for writing
        IF the file is not open THEN
            PRINT "Error: cannot open file " + path + " for writing" TO cerr
            RETURN false
        END IF
        WRITE "store_id,product_id,name,stock,status" + new line
        SET n = number of alerts
        SET i = 0
        WHILE i < n
            WRITE alerts[i].storeId, alerts[i].productId, alerts[i].name, alerts[i].stock,
                  statusName(alerts[i].level), separated by commas, + new line
            SET i = i + 1
        END WHILE
        CLOSE file
        PRINT "Exported " + n + " alerts to " + path
        RETURN true
    END

    // in main, after searchProduct
    IF opt.exportPath ≠ "" THEN
        IF NOT exportAlerts(opt.exportPath, alerts) THEN
            RETURN 1
        END IF
    END IF

## Tests

| Command | Expected | Result |
|---|---|---|
| `bin/p1 data/sample S001 P003 --export alerts.csv` | `alerts.csv` = header + 6 lines in the ALERTS order (P003, P006, P002, P008, P007, P004); `Exported 6 alerts to alerts.csv`; exit 0 | ✅ |
| `bin/p1 data/full S002 --export alerts.csv` | header + 14 lines, first `S002,P026,Nike LeBron 22,0,OUT OF STOCK` | ✅ |
| `bin/p1 data/sample S001 --export /no/such/folder/x.csv` | `Error: cannot open file ... for writing` on `cerr`, report still printed, exit 1 | ✅ |
| `bin/p1 data/edge/empty --export alerts.csv` | header only (0 alerts), no crash | ✅ |
| `bin/p1 data/sample S001 P003` (no `--export`) | output unchanged, no file written | ✅ |