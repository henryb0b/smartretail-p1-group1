# T10 – availableElsewhere(stockList, storeId, productId)

Input: `stockList` (all stock rows of every store), `storeId` (the store of the report), `productId` (the product of one alert).
Output: a string listing the **other** stores where the product is AVAILABLE (stock ≥ 6, `stockLevel(stock) == 0`), in file order, as `S001 (34), S003 (25)`. Returns `""` when no other store has it.

Brief (section 5): "For each alert, list the other stores that have the product AVAILABLE (stock ≥ 6), in the form `in stock at: S002 (12), S003 (47)`. Only report where stock is available; do not compute transfer quantities."

`printAlerts` (T09) calls this function for each alert and adds `in stock at: ...` at the end of the line. Its flowchart is updated in [T09-print-alerts.drawio.png](T09-print-alerts.drawio.png).

![Flowchart availableElsewhere](T10-available-elsewhere.drawio.png)

## Pseudocode

    START availableElsewhere(stockList, storeId, productId)
        SET result = ""
        SET n = number of rows in stockList
        SET i = 0
        WHILE i < n
            IF stockList[i].productId = productId
               AND stockList[i].storeId ≠ storeId
               AND stockLevel(stockList[i].stock) = 0 THEN
                IF result ≠ "" THEN
                    SET result = result + ", "
                END IF
                SET result = result + stockList[i].storeId + " (" + stockList[i].stock + ")"
            END IF
            SET i = i + 1
        END WHILE
        RETURN result
    END

Changes in `printAlerts` (T09):

    SET others = availableElsewhere(stockList, alerts[i].storeId, alerts[i].productId)
    ...
    IF alerts[i].stock > 0 THEN
        PRINT alerts[i].name, "stock", alerts[i].stock
    ELSE IF others ≠ "" THEN
        PRINT alerts[i].name and an empty stock column
    ELSE
        PRINT alerts[i].name
    END IF
    IF others ≠ "" THEN
        PRINT "in stock at: " + others
    END IF
    PRINT new line

## Tests

| Command | Expected | Result |
|---|---|---|
| `bin/p1 data/full S002` | Line 1: `P026 ... in stock at: S001 (6)` (stock 6 counts, TC02) | ✅ |
| `bin/p1 data/full S002` | Line 5: `P018 ... stock 1   in stock at: S001 (34), S003 (25)` | ✅ |
| `bin/p1 data/full S002` | Line 8: `P031 ... stock 1` with no `in stock at` (S001 = 0, S003 = 2) | ✅ |
| `bin/p1 data/full S002` | `P011` (S003 = 5): no `in stock at`, stock 5 is LOW STOCK, not AVAILABLE | ✅ |
| `bin/p1 data/sample S001` | Only 1 store, no `in stock at` on any line | ✅ |
| `bin/p1 data/full S999` | `0 alerts`, no crash | ✅ |