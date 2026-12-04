# T08 – addCategory, sortCategories & printCategories

## `addCategory(stats, category, isAlert)`
- Input: `stats` (`std::vector<CategoryStat>&`), `category` (`const std::string&`), `isAlert` (`bool`, true when the product is not AVAILABLE)
- Output: none; `stats` is updated (a new `CategoryStat` is added the first time a category appears, then `products` and `alerts` are counted)

## `sortCategories(stats)`
- Input: `stats` (`std::vector<CategoryStat>&`, any order)
- Output: none; `stats` is sorted ascending by `category` (selection sort, same steps as `sortProducts` in T05)

## `printCategories(stock, products, storeId)`
- Input: `stock` (`const std::vector<StockItem>&`), `products` (`const std::vector<Product>&`, sorted by `id` for `findProduct`), `storeId` (`const std::string&`)
- Output: prints the `BY CATEGORY` table (`Category`, `Products`, `Alerts`) of `storeId` to `std::cout`, sorted by category name

![Flowchart T08](T08-category-stats.drawio.png)

Pseudocode:

    FUNCTION addCategory(stats, category, isAlert)
        SET found = -1
        SET n = number of items in stats

        FOR i = 0 TO n - 1
            IF stats[i].category = category THEN
                SET found = i
                STOP the loop
            END IF
        END FOR

        IF found = -1 THEN
            CREATE newStat with newStat.category = category, products = 0, alerts = 0
            ADD newStat to the end of stats
            SET found = position of the last item in stats
        END IF

        INCREASE stats[found].products BY 1

        IF isAlert THEN
            INCREASE stats[found].alerts BY 1
        END IF
    END FUNCTION

    FUNCTION sortCategories(stats)
        SET n = number of items in stats
        FOR start = 0 TO n - 2
            SET smallest = start
            FOR i = start + 1 TO n - 1
                IF stats[i].category < stats[smallest].category THEN
                    SET smallest = i
                END IF
            END FOR
            SWAP stats[start] AND stats[smallest]
        END FOR
    END FUNCTION

    FUNCTION printCategories(stock, products, storeId)
        SET stats = empty list
        SET n = number of items in stock

        FOR i = 0 TO n - 1
            IF stock[i].storeId != storeId THEN
                SKIP to the next i
            END IF

            SET index = findProduct(products, stock[i].productId)
            IF index = -1 THEN
                SKIP to the next i
            END IF

            SET isAlert = (stockLevel(stock[i].stock) > 0)
            CALL addCategory(stats, products[index].category, isAlert)
        END FOR

        CALL sortCategories(stats)

        PRINT "BY CATEGORY"
        PRINT header "Category", "Products", "Alerts"

        SET count = number of items in stats
        FOR i = 0 TO count - 1
            PRINT stats[i].category, stats[i].products, stats[i].alerts
        END FOR

        IF count = 0 THEN
            PRINT "none"
        END IF
    END FUNCTION

An alert is any product whose `stockLevel` is not `0` (OUT OF STOCK, CRITICAL or LOW STOCK), so `Alerts` in each category counts the same products as the alert list.

Tests:

| Case | Command | Expected `BY CATEGORY` |
|---|---|---|
| `data/sample` (`S001`, brief section 6) | `./bin/p1 data/sample S001 P003` | `Running Shoes 6 4`, `Sneakers 2 2` |
| `data/full` (`S001`) | `./bin/p1 data/full S001` | `Accessories 5 1`, `Apparel 5 1`, `Basketball Shoes 3 0`, `Running Shoes 15 6`, `Sneakers 8 4`, `Trail Shoes 4 2` (alerts total 14 = 3 + 5 + 6 from the summary) |
| `data/full` (`S002`) | `./bin/p1 data/full S002` | `Accessories 5 1`, `Apparel 5 1`, `Basketball Shoes 3 2`, `Running Shoes 15 4`, `Sneakers 8 2`, `Trail Shoes 4 4` (alerts total 14 = 2 + 9 + 3) |
| `data/full` (`S003`) | `./bin/p1 data/full S003` | `Accessories 5 0`, `Apparel 5 2`, `Basketball Shoes 3 1`, `Running Shoes 15 3`, `Sneakers 8 3`, `Trail Shoes 4 1` (alerts total 10 = 1 + 5 + 4) |
| Duplicate key (`S001`, `P004`) | `./bin/p1 data/full S001` | `P004` is counted once in `Running Shoes` (the duplicate line is skipped by `loadStock`) |
| Unknown store | `./bin/p1 data/full S999` | Header, then `none`; no crash |
| `data/edge/empty` | `./bin/p1 data/edge/empty` | Header, then `none`; no crash |
| `data/edge/dirty` | `./bin/p1 data/edge/dirty` | `Running Shoes 1 1` (only `S001,P001,4` is valid) |
