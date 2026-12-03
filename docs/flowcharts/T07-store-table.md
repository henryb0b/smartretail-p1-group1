# T07 – printStoreTable & countByLevel

## `countByLevel(stock, storeId, outCount, critCount, lowCount, availCount)`
- Input: `stock` (`const std::vector<StockItem>&`), `storeId` (`const std::string&`)
- Output (via reference parameters): `outCount`, `critCount`, `lowCount`, `availCount` (`int&`)

## `printStoreTable(stock, storeId)`
- Input: `stock` (`const std::vector<StockItem>&`), `storeId` (`const std::string&`)
- Output: Prints the shelf status table (`Product`, `Stock`, `Status`), status summary counts, `Lowest stock`, and `Most urgent` for `storeId` to `std::cout`.

![Flowchart T07](T07-store-table.drawio.png)

Pseudocode:

    FUNCTION countByLevel(stock, storeId, outCount, critCount, lowCount, availCount)
        SET outCount = 0
        SET critCount = 0
        SET lowCount = 0
        SET availCount = 0

        FOR i = 0 TO stock.size() - 1
            IF stock[i].storeId != storeId THEN
                CONTINUE
            END IF

            SET level = stockLevel(stock[i].stock)
            IF level == 1 THEN
                INCREMENT outCount
            ELSE IF level == 2 THEN
                INCREMENT critCount
            ELSE IF level == 3 THEN
                INCREMENT lowCount
            ELSE
                INCREMENT availCount
            END IF
        END FOR
    END FUNCTION

    FUNCTION printStoreTable(stock, storeId)
        PRINT "SMART SHELF REPORT - " + storeId
        PRINT "--------------------------------"
        PRINT header ("Product", "Stock", "Status")

        SET hasItem = false
        SET hasUrgent = false
        SET lowestStock = 0, lowestId = ""
        SET urgentLevel = 0, urgentStock = 0, urgentId = ""
        SET i = 0

        FOR i = 0 TO stock.size() - 1
            IF stock[i].storeId != storeId THEN
                CONTINUE
            END IF

            SET level = stockLevel(stock[i].stock)
            SET status = statusName(level)
            PRINT stock[i].productId, stock[i].stock, status

            IF NOT hasItem OR stock[i].stock < lowestStock OR
               (stock[i].stock == lowestStock AND stock[i].productId < lowestId) THEN
                SET hasItem = true
                SET lowestStock = stock[i].stock
                SET lowestId = stock[i].productId
            END IF

            IF level > 0 THEN
                IF NOT hasUrgent OR level < urgentLevel OR
                   (level == urgentLevel AND stock[i].stock < urgentStock) OR
                   (level == urgentLevel AND stock[i].stock == urgentStock AND stock[i].productId < urgentId) THEN
                    SET hasUrgent = true
                    SET urgentLevel = level
                    SET urgentStock = stock[i].stock
                    SET urgentId = stock[i].productId
                END IF
            END IF
        END FOR

        IF NOT hasItem THEN
            PRINT "No products for store " + storeId
        END IF

        CALL countByLevel(stock, storeId, outCount, critCount, lowCount, availCount)

        PRINT "Summary"
        PRINT "Out of stock : " + outCount
        PRINT "Critical     : " + critCount
        PRINT "Low stock    : " + lowCount
        PRINT "Available    : " + availCount

        IF hasItem THEN
            PRINT "Lowest stock : " + lowestId + " (" + lowestStock + ")"
        ELSE
            PRINT "Lowest stock : none"
        END IF

        IF hasUrgent THEN
            PRINT "Most urgent  : " + urgentId
        ELSE
            PRINT "Most urgent  : none"
        END IF
    END FUNCTION

Tests:

| Case | Command / Input | Expected Summary |
|---|---|---|
| `data/sample` (`S001`) | `./bin/p1 data/sample S001 P003` | `Out: 1, Crit: 2, Low: 3, Avail: 2`, `Lowest: P003 (0)`, `Most urgent: P003` |
| `data/full` (`S001`) | `./bin/p1 data/full S001` | Filters only `S001`, prints 40 `S001` rows + summary (`Out: 3, Crit: 5, Low: 6, Avail: 26`, `Lowest: P003 (0)`, `Most urgent: P003`) |
| `data/full` (`S002`) | `./bin/p1 data/full S002` | Filters only `S002`, prints 40 `S002` rows + summary (`Out: 2, Crit: 9, Low: 3, Avail: 26`, `Lowest: P026 (0)`, `Most urgent: P026`) |
| `data/edge/empty` | `./bin/p1 data/edge/empty S001` | No crash, prints `No products for store S001`, all counts `0`, `Lowest stock : none`, `Most urgent : none` |
| `data/sample` (`S999`) | `./bin/p1 data/sample S999` | No crash, prints `No products for store S999`, all counts `0`, `Lowest stock : none`, `Most urgent : none` |
| `data/edge/dirty` | `./bin/p1 data/edge/dirty S001` | Skips invalid CSV lines with warnings, prints valid rows + summary without crashing |
| All `AVAILABLE` store | Unit test (`stock = 12, 8`) | `Out: 0, Crit: 0, Low: 0, Avail: 2`, `Lowest: P001 (8)`, `Most urgent : none` |
